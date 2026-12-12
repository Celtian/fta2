// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/localization_probe_internal.h"
#include "platform/probe.h"
#include "platform/resources.h"
#include "saga2/saga2.h"

#include "saga2/actor.h"
#include "saga2/audio.h"
#include "saga2/beegee.h"
#include "saga2/button.h"
#include "saga2/calendar.h"
#include "saga2/contain.h"
#include "saga2/display.h"
#include "saga2/document.h"
#include "saga2/fontlib.h"
#include "saga2/gpointer.h"
#include "saga2/grabinfo.h"
#include "saga2/grequest.h"
#include "saga2/intrface.h"
#include "saga2/modal.h"
#include "saga2/palette.h"
#include "saga2/player.h"
#include "saga2/script.h"
#include "saga2/speech.h"
#include "saga2/uidialog.h"
#include "saga2/vpal.h"
#include <cctype>
#include <fstream>
#include <set>

namespace Saga2 {
extern BackWindow* mainWindow;
void requestDisplayModeChange();
void reDrawScreen();
void buildText(uint16 textScript);
int16 FileDialog(int16 fileProcess);
extern char bookText[];
extern GfxCompImage* namePlates[kNumViews];
extern GfxOwnerSelCompButton* speechTextBtn;
extern GfxCompButton* menConBtn;
extern CDocumentAppearance bookAppearance, scrollAppearance, parchAppearance;
uint8* segmentAddress(uint16 segment, uint16 offset);
} // namespace Saga2

namespace Native::LocalizationProbe {
void key(SDL_Keycode code) {
    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.key = code;
    event.key.down = true;
    require(SDL_PushEvent(&event), "cannot inject keyboard input");
}
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(String("Localization probe: ") + message);
}

void screenshotHotkey() {
    g_platform->updateScreen();
    key(SDLK_PRINTSCREEN);
    Event event;
    bool saved = false;
    while (g_platform->pollEvent(event)) {
        require(event.type != EVENT_KEYDOWN, "Print Screen reached game keyboard dispatch");
        saved |= event.type == EVENT_SCREENSHOT && event.screenshotSaved;
    }
    require(saved, "document/gameplay screenshot was not saved");
}

void setLanguage(Language value) {
    requestLanguage(value);
    applyPendingLanguage();
    Saga2::g_vm->syncSoundSettings();
    Saga2::reDrawScreen();
}

void checkCreditsText(uint16 script, Language value) {
    using namespace Saga2;
    if (script == resImports->reserved[0]) {
        require(std::strstr(bookText, value == Language::Czech     ? "Hlavn\355 scen\341rista"
                                      : value == Language::Spanish ? "guionista"
                                      : value == Language::French  ? "Auteur principal"
                                                                   : "Lead writer"),
                "credits role was not localized");
        require(std::strstr(bookText, "Matthew T. Kuzma") &&
                    std::strstr(bookText, "The Faery Tale Adventure licensed"),
                "credits changed author or licensing text");
    }
}

static std::set<std::pair<uint16, int>> collectDocumentScripts() {
    using namespace Saga2;
    std::set<std::pair<uint16, int>> scripts;
    scripts.emplace(resImports->reserved[0], 0);
    for (int id = 0; id < objectCount; ++id) {
        auto* object = GameObject::objectAddress(id);
        auto* prototype = object->proto();
        if (!prototype || !object->getExtra())
            continue;
        if (dynamic_cast<BookProto*>(prototype))
            scripts.emplace(object->getExtra(), prototype->appearanceType);
        else if (dynamic_cast<ScrollProto*>(prototype))
            scripts.emplace(object->getExtra(), 1);
    }
    return scripts;
}

static std::vector<byte> documentPixels(const Saga2::Rect16& box) {
    auto* screen = g_platform->lockScreen();
    std::vector<byte> result;
    for (int y = box.y; y < box.y + box.height; ++y) {
        auto* row =
            static_cast<byte*>(screen->pixels) + y * screen->pitch + box.x;
        result.insert(result.end(), row, row + box.width);
    }
    g_platform->unlockScreen();
    return result;
}

unsigned documents(const Path& output, unsigned& screenshots) {
    using namespace Saga2;
    const auto scripts = collectDocumentScripts();
    unsigned pages = 0, redrawChecks = 0, wheelChecks = 0, multipageDocuments = 0;
    for (bool wide : {false, true})
        for (bool sidebar : {false, true}) {
            ConfMan.setBool("widescreen", wide);
            ConfMan.setBool("alternate_sidebar", sidebar);
            requestDisplayModeChange();
            applyPendingDisplayMode();
            for (auto value :
                 {Language::English, Language::Czech, Language::Spanish, Language::French}) {
                setLanguage(value);
                bool captured[3]{};
                bool capturedPaging[3]{};
                for (auto [script, appearance] : scripts) {
                    require(appearance >= 0 && appearance <= 2, "unknown document appearance");
                    const auto overflowsBeforeAssembly = textOverflowCount();
                    buildText(script);
                    if (textOverflowCount() != overflowsBeforeAssembly)
                        warning("Document assembly overflow: script=%u language=%s", script,
                                languageCode(value));
                    checkCreditsText(script, value);
                    auto& app = appearance == 0   ? bookAppearance
                                : appearance == 1 ? scrollAppearance
                                                  : parchAppearance;
                    CDocument document(app, bookText, &Script10Font, 0);
                    require(document.open(), "cannot open document");
                    const auto box = document.getExtent();
                    std::vector<std::vector<byte>> cleanPages;
                    auto wheel = [&](float delta) {
                        Event event{};
                        event.type = EVENT_MOUSEWHEEL;
                        event.mouse.x = box.x + 80;
                        event.mouse.y = box.y + 80;
                        event.wheelY = delta;
                        g_vm->_toolBase->handleMouse(event, 0);
                        ++wheelChecks;
                    };
                    if (script == resImports->reserved[0]) {
                        // Capture every credits spread, including fragmented role descriptions.
                        for (int page = 0; page < document.pageCount(); page += app.numPages) {
                            document.gotoPage(page);
                            g_platform->capture(output / String::format("credits-%d-%d-%d-%d.ppm",
                                                                        wide, sidebar, int(value),
                                                                        page)
                                                             .c_str());
                        }
                    }
                    for (int page = 0; page < document.pageCount(); page += app.numPages) {
                        document.gotoPage(page);
                        const auto incremental = documentPixels(box);
                        static_cast<gWindow&>(document).draw();
                        cleanPages.push_back(documentPixels(box));
                        if (incremental != cleanPages.back()) {
                            g_platform->capture(output / "document-redraw-clean.ppm");
                            throw std::runtime_error(
                                String::format("Document redraw differs: script=%u appearance=%d "
                                               "wide=%d sidebar=%d language=%d page=%d",
                                               script, appearance, wide, sidebar, int(value), page)
                                    .c_str());
                        }
                        ++redrawChecks;
                        if (!sidebar && page == 0 && !captured[appearance]) {
                            screenshotHotkey();
                            ++screenshots;
                            g_platform->capture(output / String::format("document-%u-%d-%d-%d.ppm",
                                                                        script, appearance, wide,
                                                                        int(value))
                                                             .c_str());
                            captured[appearance] = true;
                        }
                        ++pages;
                    }
                    if (document.pageCount() > app.numPages) {
                        ++multipageDocuments;
                    }
                    // Compare reverse navigation with independently repainted pages. Vertical
                    // documents use the same wheel dispatcher as normal gameplay, including limits.
                    for (int spread = int(cleanPages.size()) - 1; spread >= 0; --spread) {
                        if (appearance) {
                            wheel(spread == int(cleanPages.size()) - 1 ? -1 : 1);
                        } else {
                            document.gotoPage(spread * app.numPages);
                        }
                        require(document.currentPage() == spread * app.numPages,
                                "document reverse navigation selected the wrong page");
                        require(documentPixels(box) == cleanPages[spread],
                                "document reverse navigation retained another page's pixels");
                        ++redrawChecks;
                    }
                    if (appearance) {
                        for (int page = 0; page <= document.pageCount(); ++page) {
                            wheel(page == 0 ? 1 : -1);
                            const int expected = std::min(page, int(document.pageCount()) - 1);
                            require(document.currentPage() == expected &&
                                        documentPixels(box) == cleanPages[expected],
                                    "document forward wheel retained another page's pixels");
                            ++redrawChecks;
                            if (!capturedPaging[appearance] && document.pageCount() > 1 && page < 2)
                                g_platform->capture(
                                    output / String::format("paging-%d-%d-%d-%d-%d.ppm", appearance,
                                                            wide, sidebar, int(value), page)
                                                 .c_str());
                        }
                        if (document.pageCount() > 1)
                            capturedPaging[appearance] = true;
                    }
                    document.close();
                    if (GameMode::_newmodeFlag)
                        GameMode::update();
                }
            }
        }
    std::ofstream(output / "documents.json")
        << "{\"scripts\":" << scripts.size() << ",\"page_spreads\":" << pages
        << ",\"redraw_comparisons\":" << redrawChecks << ",\"wheel_checks\":" << wheelChecks
        << ",\"multipage_documents\":" << multipageDocuments << "}\n";
    return pages;
}

unsigned placards(const Path& output) {
    using namespace Saga2;
    auto* table = segmentAddress(71, 2);
    const int count = READ_LE_UINT16(table) / 2;
    unsigned cases = 0;
    for (bool wide : {false, true}) {
        for (bool sidebar : {false, true}) {
            ConfMan.setBool("widescreen", wide);
            ConfMan.setBool("alternate_sidebar", sidebar);
            requestDisplayModeChange();
            applyPendingDisplayMode();
            for (auto value :
                 {Language::English, Language::Czech, Language::Spanish, Language::French}) {
                setLanguage(value);
                for (int i = 0; i < count; ++i) {
                    const char* original =
                        reinterpret_cast<const char*>(table + READ_LE_UINT16(table + 2 * i));
                    if (strchr(original, '%'))
                        continue;
                    const char* translated = localizedScript(71, 2, i, original, value);
                    const auto before = textOverflowCount();
                    textPallete pal(62, 64, 67, 11, 23, 17);
                    CPlacardWindow window(Rect16(201, 111, 238, 145), 0, nullptr,
                                          const_cast<char*>(translated), pal, &Plate18Font);
                    if (textOverflowCount() != before)
                        warning("Placard overflow: script:71:2:%d language=%s", i,
                                languageCode(value));
                    ++cases;
                }
                int ticks = 0;
                gameFrameHook = [&] {
                    require(++ticks < 10, "message dialog did not close");
                    if (!ModalWindow::_current)
                        return;
                    g_platform->capture(
                        output / String::format("message-%s.ppm", languageCode(value)).c_str());
                    key(SDLK_ESCAPE);
                };
                userDialog("Load Game", "No saved games yet.\nUse Save in Options to create one.",
                           "OK", nullptr, nullptr);
                gameFrameHook = {};
            }
        }
    }
    return cases;
}

} // namespace Native::LocalizationProbe
