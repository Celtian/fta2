// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/localization.h"
#include "platform/resources.h"
#include "saga2/gdraw.h"
#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>

namespace Native {
namespace {
struct CatalogEntry {
    const char* key;
    const char* hash;
    const char* text;
};
#include "localization-data.inc"
Language current = Language::English;
std::optional<Language> pending;
std::set<String> reported;
unsigned overflows = 0;


const CatalogEntry* find(const String& key, Language value) {
    const String qualified = String(languageCode(value)) + ":" + key;
    auto it = std::lower_bound(
        std::begin(catalog), std::end(catalog), qualified,
        [](const CatalogEntry& entry, const String& value) { return entry.key < value; });
    return it != std::end(catalog) && it->key == qualified ? it : nullptr;
}

void missing(const String& key, Language value) {
    const String qualified = String(languageCode(value)) + ":" + key;
    if (reported.size() < 4096 && reported.insert(qualified).second)
        warning("Missing or stale %s translation: %s", languageCode(value), key.c_str());
}

} // namespace

const char* languageCode(Language value) {
    switch (value) {
    case Language::Czech:
        return "cs";
    case Language::Spanish:
        return "es";
    case Language::French:
        return "fr";
    default:
        return "en";
    }
}
bool validLanguage(uint8 value) { return value <= static_cast<uint8>(Language::French); }
Language language() { return current; }
Language requestedLanguage() { return pending.value_or(current); }
void initializeLanguage() {
    const String setting = ConfMan.getPath("language").toString();
    current = Language::English;
    for (auto value : {Language::Czech, Language::Spanish, Language::French})
        if (setting == languageCode(value))
            current = value;
    if (!setting.empty() && setting != languageCode(current))
        warning("Unknown configured language; using English");
    pending.reset();
    reported.clear();
    overflows = 0;
}
void requestLanguage(Language value) { pending = value; }
bool applyPendingLanguage() {
    if (!pending)
        return false;
    const Language value = *pending;
    pending.reset();
    if (value == current)
        return false;
    current = value;
    ConfMan.setPath("language", Path(languageCode(value)));
    if (value != Language::English)
        ConfMan.setBool("subtitles", true);
    ConfMan.flushToDisk();
    return true;
}
LocalizedMessage LocalizedMessage::text(String key, String original) {
    LocalizedMessage result;
    result.key = std::move(key);
    result.original = std::move(original);
    return result;
}
LocalizedMessage LocalizedMessage::ui(const char* original) {
    return text("ui:" + sha256(reinterpret_cast<const byte*>(original), std::strlen(original)),
                original);
}
LocalizedMessage LocalizedMessage::name(uint16 index, const char* original) {
    return text(String::format("name:%u", index), original);
}
LocalizedMessage LocalizedMessage::number(int value) {
    auto result = text({}, {});
    result.integer = value;
    return result;
}
static String renderMessageArgument(const LocalizedMessage& input, char type, Language value) {
    if (type == 'x' && input.integer)
        return String::format("%x", static_cast<unsigned>(*input.integer));
    if (type == 'u' && input.integer)
        return String::format("%u", static_cast<unsigned>(*input.integer));
    return input.render(value);
}

String LocalizedMessage::render(Language value) const {
    if (englishOnly && value != Language::English)
        return {};
    if (integer)
        return String::format("%d", *integer);
    const char* format =
        key.empty() ? original.c_str() : translateKey(key, original.c_str(), value);
    if (!formatted)
        return format;
    String result;
    size_t argument = 0;
    for (size_t position = 0; format[position]; ++position) {
        if (format[position] != '%' || !format[position + 1]) {
            result += format[position];
            continue;
        }
        const char type = format[++position];
        if (type == '%') {
            result += '%';
        } else if (std::strchr("sdxnu", type) && argument < arguments.size()) {
            const auto& input = arguments[argument++];
            result += renderMessageArgument(input, type, value);
        } else {
            // SAGA stringf writes the character following an unknown percent escape.
            result += type;
        }
    }
    return result;
}
const char* translateKey(const String& key, const char* original, Language value) {
    if (!original || value == Language::English)
        return original;
    const auto* entry = find(key, value);
    if (entry &&
        sha256(reinterpret_cast<const byte*>(original), std::strlen(original)) == entry->hash)
        return entry->text ? entry->text : original;
    missing(key, value);
    return original;
}
const char* ui(const char* original, bool reportMissing) {
    if (!original || current == Language::English)
        return original;
    const String hash = sha256(reinterpret_cast<const byte*>(original), std::strlen(original));
    const auto* entry = find("ui:" + hash, current);
    if (!entry && reportMissing && *original)
        missing("ui:" + hash, current);
    // Dynamic/previously translated text is allowed through unchanged.
    return entry && entry->text ? entry->text : original;
}
const char* localizedName(uint16 index, const char* original) {
    return translateKey(String::format("name:%u", index), original, current);
}
const char* localizedScript(uint16 segment, uint16 table, uint16 index, const char* original,
                            Language value) {
    return translateKey(String::format("script:%u:%u:%u", segment, table, index), original, value);
}
int czechPlural(unsigned count) { return count == 1 ? 0 : count >= 2 && count <= 4 ? 1 : 2; }
String countedName(uint16 index, const char* original, unsigned count) {
    const int form = current == Language::Czech    ? czechPlural(count)
                     : current == Language::French ? (count <= 1 ? 0 : 1)
                                                   : (count == 1 ? 0 : 1);
    const String key = String::format("ui:plural.%u.%d", index, form);
    const auto* entry = find(key, current);
    if (current != Language::English && entry &&
        sha256(reinterpret_cast<const byte*>(original), std::strlen(original)) == entry->hash)
        return String::format("%u %s", count, entry->text);
    if (current != Language::English) {
        missing(key, current);
        return String::format("%u x %s", count, localizedName(index, original));
    }
    return String::format("%u %ss", count, original);
}
static bool glyphRowHasInk(const Saga2::gFont* font, byte glyph, int y) {
    for (int x = 0; x < font->charWidth[glyph]; ++x)
        if (font->fontdata[y * font->rowMod + font->charXOffset[glyph] + x / 8] & (0x80 >> (x % 8)))
            return true;
    return false;
}

static int textInkHeight(const char* text, Saga2::gFont* font) {
    int top = font->height, bottom = -1;
    for (const auto* p = reinterpret_cast<const byte*>(text); *p; ++p)
        for (int y = 0; y < font->height; ++y)
            if (glyphRowHasInk(font, *p, y)) {
                top = std::min(top, y);
                bottom = std::max(bottom, y);
            }
    return bottom < top ? 0 : bottom - top + 1;
}
void checkTextFit(const char* text, Saga2::gFont* font, int width, int height, int styles,
                  const char* context) {
    if (!text || current == Language::English || !font)
        return;
    font = localizedFont(font, current);
    int inkHeight = textInkHeight(text, font);
    if (styles & Saga2::kTextStyleOutline)
        inkHeight += 2;
    else if (styles & Saga2::kTextStyleThickOutline)
        inkHeight += 4;
    if (styles & Saga2::kTextStyleShadow)
        ++inkHeight;
    const int textWidth = Saga2::TextWidth(font, text, -1, styles);
    if (textWidth > width || inkHeight > height)
        reportTextOverflow(context, textWidth, inkHeight, width, height);
}
void reportTextOverflow(const char* context, int width, int height, int availableWidth,
                        int availableHeight) {
    ++overflows;
    warning("Localized text exceeds %s bounds: %d x %d needs %d x %d", context, availableWidth,
            availableHeight, width, height);
}
unsigned textOverflowCount() { return overflows; }
void resetTextOverflowCount() { overflows = 0; }
} // namespace Native
