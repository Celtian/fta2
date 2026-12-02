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

namespace Native {
namespace {
using namespace LocalizationProbe;

void requirePortraitFrame(const std::vector<byte>& pixels, const std::vector<byte>& original) {
    for (int y = 0; y < 15; ++y)
        for (int x = 0; x < 65; ++x) {
            if (y >= 2 && x >= 10 && x < 56)
                continue;
            require(pixels[y * 65 + x] == original[y * 65 + x],
                    "localized portrait name damaged its frame");
        }
}

void portraitPlates(const Path& output) {
    using namespace Saga2;
    std::vector<byte> originals[kNumViews];
    for (auto value : {Language::English, Language::Czech, Language::Spanish, Language::French}) {
        setLanguage(value);
        for (int brother = 0; brother < kNumViews; ++brother) {
            auto* plate = namePlates[brother];
            const auto box = plate->getExtent();
            gPixelMap map;
            map._size = Point16(65, 15);
            std::vector<byte> pixels(map.bytes(), 0);
            map._data = pixels.data();
            gPort port;
            port.setMap(&map);
            plate->drawClipped(port, Point16(box.x, box.y), box);
            if (value == Language::English) {
                originals[brother] = pixels;
            } else if (brother == 2 || value != Language::Czech) {
                require(pixels == originals[brother], "Kevin's original name plate changed");
            } else {
                require(std::count(pixels.begin(), pixels.end(), byte(10)) >= 40,
                        "localized portrait name lost its bold white lettering");
                require(pixels != originals[brother], "portrait name was not translated");
                requirePortraitFrame(pixels, originals[brother]);
            }
            std::ofstream file(
                output / String::format("portrait-plate-%d-%d.raw", brother, int(value)).c_str(),
                std::ios::binary);
            file.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
        }
        g_platform->capture(output / String::format("portraits-%d.ppm", int(value)).c_str());
    }
}

unsigned manaTooltips(const Path& output) {
    using namespace Saga2;
    const char* english[] = {
        "Red Mana:", "Orange Mana:", "Yellow Mana:", "Green Mana:", "Blue Mana:", "Purple Mana:"};
    const char* czech[] = {"\310erven\341 mana:", "Oran\236ov\341 mana:", "\216lut\341 mana:",
                           "Zelen\341 mana:",     "Modr\341 mana:",       "Fialov\341 mana:"};
    const char* spanish[] = {"Man\341 rojo:",  "Man\341 naranja:", "Man\341 amarillo:",
                             "Man\341 verde:", "Man\341 azul:",    "Man\341 violeta:"};
    const char* french[] = {"Mana rouge :", "Mana orange :", "Mana jaune :",
                            "Mana vert :",  "Mana bleu :",   "Mana violet :"};
    const auto originalBrother = getCenterActorPlayerID();
    const bool individual = g_vm->_indivControlsFlag;
    unsigned cases = 0;
    for (bool wide : {false, true})
        for (bool sidebar : {false, true}) {
            ConfMan.setBool("widescreen", wide);
            ConfMan.setBool("alternate_sidebar", sidebar);
            requestDisplayModeChange();
            applyPendingDisplayMode();
            for (int brother = 0; brother < kNumViews; ++brother) {
                setCenterBrother(brother);
                setControlPanelsToIndividualMode(brother);
                for (int color = 0; color < 6; ++color)
                    for (auto value : {Language::English, Language::Czech, Language::Spanish,
                                       Language::French}) {
                        g_vm->_toolBase->leavePanel();
                        setLanguage(value);
                        const auto region = ManaIndicator->getManaRegionRect(color);
                        Event hover{};
                        hover.type = EVENT_MOUSEMOVE;
                        hover.mouse.x = region.x + region.width / 2;
                        hover.mouse.y = region.y + region.height / 2;
                        g_vm->_pointer->move(Point16(hover.mouse.x, hover.mouse.y));
                        g_vm->_toolBase->handleMouse(hover, 0);
                        const auto actual = CursorMan.pixels;
                        const auto width = CursorMan.w, height = CursorMan.h;
                        auto* player = g_vm->_playerList[brother];
                        const auto expected = String::format(
                            "%s %d/%d",
                            value == Language::Czech     ? czech[color]
                            : value == Language::Spanish ? spanish[color]
                            : value == Language::French  ? french[color]
                                                         : english[color],
                            player->getEffStats()->mana(color), player->getBaseStats().mana(color));
                        g_vm->_mouseInfo->setText(expected.c_str());
                        require(actual == CursorMan.pixels && width == CursorMan.w &&
                                    height == CursorMan.h,
                                String::format("mana tooltip mismatch: brother=%d color=%d "
                                               "language=%d actual=%dx%d expected=%dx%d",
                                               brother, color, int(value), width, height,
                                               CursorMan.w, CursorMan.h)
                                    .c_str());
                        // Capture the actual cursor bitmap, which includes the outlined tooltip.
                        if (brother == 0 && color == 4) {
                            byte palette[768];
                            g_platform->getPaletteManager()->grabPalette(palette, 0, 256);
                            std::ofstream capture(output /
                                                      String::format("mana-tooltip-%d-%d-%d.ppm",
                                                                     wide, sidebar, int(value))
                                                          .c_str(),
                                                  std::ios::binary);
                            capture << "P6\n" << width << ' ' << height << "\n255\n";
                            for (byte pixel : actual)
                                capture.write(reinterpret_cast<char*>(palette + pixel * 3), 3);
                        }
                        ++cases;
                    }
            }
        }
    g_vm->_toolBase->leavePanel();
    g_vm->_mouseInfo->setText(nullptr);
    setCenterBrother(originalBrother);
    if (individual)
        setControlPanelsToIndividualMode(originalBrother);
    else
        setControlPanelsToTrioMode();
    return cases;
}
unsigned nameBounds() {
    using namespace Saga2;
    unsigned cases = 0;
    for (auto value : {Language::Czech, Language::Spanish, Language::French}) {
        setLanguage(value);
        for (uint16 index = 0; index < g_vm->_nameList.size(); ++index) {
            const char* text = localizedName(index, g_vm->_nameList[index]);
            if (!*text)
                continue;
            require(strlen(text) < 54,
                    String::format("name:%u exceeds the tooltip base-name buffer (%s)", index,
                                   languageCode(value))
                        .c_str());
            checkTextFit(text, &Helv11Font, 630, Helv11Font.height + 2, kTextStyleOutline,
                         "NAME tooltip");
            ++cases;
        }
    }
    return cases;
}

void statusMessages() {
    using namespace Saga2;
    class ProbeStatusLine : public CStatusLine {
      public:
        using CStatusLine::CStatusLine;
        String text() const { return _lineBuf; }
        gFont* font() const { return _buttonFont; }
    };
    setLanguage(Language::English);
    gPanelList controls(*mainWindow);
    textPallete pal(42, 45, 50, 43, 49, 52);
    for (auto value : {Language::Czech, Language::Spanish, Language::French}) {
        auto* line = new ProbeStatusLine(controls, Rect16(49, 445, 407, 15), "", &Script10Font, 0,
                                         pal, 5, 0, nullptr);
        auto first = LocalizedMessage::ui("%s is hurt.");
        first.formatted = true;
        first.arguments.push_back(LocalizedMessage::name(545, "Julian"));
        auto second = LocalizedMessage::ui("%s is badly wounded!");
        second.formatted = true;
        second.arguments.push_back(LocalizedMessage::name(545, "Julian"));
        line->setLocalizedLine(first, 5);
        line->setLocalizedLine(second, 5);
        const auto firstLocalized = first.render(value);
        // Destroy the caller's inputs before either message is displayed.
        first = {};
        second = {};
        line->experationCheck();
        require(line->text() == "Julian is hurt.", "initial status changed");
        setLanguage(value);
        line->refreshLanguage();
        require(line->text() == firstLocalized, "active status did not refresh");
        require(line->font() == localizedFont(&Script10Font, value), "status font did not refresh");
        const auto previousTime = gameTime;
        gameTime = previousTime + 6;
        line->experationCheck();
        gameTime = previousTime;
        auto expected = LocalizedMessage::ui("%s is badly wounded!");
        expected.formatted = true;
        expected.arguments.push_back(LocalizedMessage::name(545, "Julian"));
        require(line->text() == expected.render(value), "queued status did not refresh");
        setLanguage(Language::English);
        line->refreshLanguage();
        require(line->text() == "Julian is badly wounded!" && line->font() == &Script10Font,
                "status did not restore English");
        line->clear();
    }
}

void speechSaves(const Path& output) {
    using namespace Saga2;
    g_vm->saveGameState(8, "Localization baseline", false);
    cleanupSpeechTasks();
    setLanguage(Language::Czech);
    auto* first = speechList.newTask(getCenterActorID(), Speech::kSpNoAnimate);
    auto* second = speechList.newTask(getCenterActorID(), Speech::kSpNoAnimate);
    require(first && second, "cannot construct speech fixtures");
    char canonical[] = "Synthetic choice: @Yes@No";
    char canonical2[] = "Synthetic continued speech";
    first->append(canonical, 0, "Zkou\232ka: @Ano@Ne");
    second->append(canonical2, 0, "Pokra\350ov\341n\355 zkou\232ky");
    first->activate();
    require(g_vm->saveGameState(9, "Localized speech", false) == kNoError, "speech save failed");
    setLanguage(Language::English);
    g_vm->loadGameState(9);
    require(language() == Language::English && speechList.speechCount() == 2 &&
                speechList.currentActive()->textLanguage() == Language::Czech,
            String::format(
                "localized save language=%d count=%d speechLanguage=%d", int(language()),
                speechList.speechCount(),
                speechList.currentActive() ? int(speechList.currentActive()->textLanguage()) : -1)
                .c_str());
    updateSpeech();
    require(speechButtonCount == 2, "restored localized choices changed");
    g_platform->capture(output / "speech-restored.ppm");
    g_vm->saveGameState(10, "Localized speech restored", false);
    g_vm->loadGameState(8);
    require(language() == Language::English, "old save changed the selected language");
}

void mixedSpeechSaves(const Path& output) {
    using namespace Saga2;
    cleanupSpeechTasks();
    setLanguage(Language::Spanish);
    auto* first = speechList.newTask(getCenterActorID(), Speech::kSpNoAnimate);
    require(first, "cannot create Spanish speech fixture");
    char canonical[] = "Synthetic choice: @Yes@No";
    first->append(canonical, 0, "Prueba: @S\355@No");
    setLanguage(Language::French);
    auto* second = speechList.newTask(getCenterActorID(), Speech::kSpNoAnimate);
    require(second, "cannot create French speech fixture");
    char canonical2[] = "Synthetic continued speech";
    second->append(canonical2, 0, "R\351plique fran\347aise");
    first->activate();
    require(g_vm->saveGameState(11, "Mixed localized speech", false) == kNoError,
            "mixed speech save failed");
    setLanguage(Language::English);
    g_vm->loadGameState(11);
    auto* pending = speechList.findSpeech(getCenterActorID());
    require(language() == Language::English && speechList.speechCount() == 2 &&
                speechList.currentActive() && pending &&
                speechList.currentActive()->textLanguage() == Language::Spanish &&
                pending->textLanguage() == Language::French,
            "mixed speech languages were not restored independently");
    updateSpeech();
    require(speechButtonCount == 2, "restored Spanish choices changed");
    g_platform->capture(output / "speech-restored-es.ppm");
    require(g_vm->saveGameState(12, "Mixed speech restored", false) == kNoError,
            "mixed speech resave failed");
    g_vm->loadGameState(8);
    require(language() == Language::English, "old save changed the selected language");
}

void speechVoices(const Path& output) {
    using namespace Saga2;
    const bool previous = ConfMan.getBool("subtitles");
    for (auto value : {Language::Czech, Language::Spanish, Language::French}) {
        setLanguage(value);
        const char* display = value == Language::Czech     ? "Zkou\232ka \350esk\375ch titulk\371"
                              : value == Language::Spanish ? "Prueba de subt\355tulos"
                                                           : "Test des sous-titres fran\347ais";
        for (int variant = 0; variant < 3; ++variant) {
            ConfMan.setBool("subtitles", variant == 0);
            g_vm->syncSoundSettings();
            auto* speech = speechList.newTask(getCenterActorID(), Speech::kSpNoAnimate);
            require(speech != nullptr, "cannot create voice fixture");
            char canonical[] = "Synthetic voice fixture";
            require(speech->append(canonical, variant == 2 ? 9999 : 1, display),
                    "voice append failed");
            speech->activate();
            updateSpeech();
            require(speechList.currentActive() == speech, "voice fixture finished too early");
            const auto* pixels = speech->_speechImage._data;
            const bool glyphs = std::any_of(pixels, pixels + speech->_speechImage.bytes(),
                                            [](byte p) { return p; });
            require(glyphs == (variant != 1 || voiceArchive.empty()),
                    "Translated subtitle fallback changed");
            if (variant != 2 && !voiceArchive.empty())
                require(!g_vm->_audio->_speechQueue.empty(), "English recording was not retained");
            g_platform->capture(
                output /
                String::format("speech-voice-%s-%d.ppm", languageCode(value), variant).c_str());
            speech->abortSpeech();
            speech->dispose();
        }
    }
    ConfMan.setBool("subtitles", previous);
    g_vm->syncSoundSettings();
}

unsigned aboutDialogCases(const Path& output) {
    using namespace Saga2;
    const bool originalPanel = g_vm->_indivControlsFlag;
    const int brother = indivBrother;
    const auto calendar = *g_vm->_calendar;
    const auto theme = g_vm->_grandMasterFTA->_currentTheme;
    g_vm->_calendar->_hour = g_vm->_calendar->_frameInHour = 0;
    g_vm->_grandMasterFTA->_currentTheme = 0;
    unsigned cases = 0;
    for (bool wide : {false, true})
        for (bool sidebar : {false, true})
            for (bool individual : {false, true})
                for (auto value :
                     {Language::English, Language::Czech, Language::Spanish, Language::French}) {
                    ConfMan.setBool("widescreen", wide);
                    ConfMan.setBool("alternate_sidebar", sidebar);
                    requestDisplayModeChange();
                    applyPendingDisplayMode();
                    setLanguage(value);
                    if (individual)
                        setControlPanelsToIndividualMode(0);
                    else
                        setControlPanelsToTrioMode();
                    reDrawScreen();
                    require(AboutButton && AboutButton->getEnabled(), "About icon missing");
                    const auto box = AboutButton->getExtent();
                    require(box.x == 443 + displayLayout().sidebarOffset && box.y == 445 &&
                                box.width == 14 && box.height == 15,
                            "About icon is outside the status bar");
                    require(StatusLine->getExtent().x + StatusLine->getExtent().width < box.x,
                            "Status text overlaps the About icon");
                    const auto actor = getCenterActorID();
                    const auto position = centerActorCoords();
                    Event hover{};
                    hover.type = EVENT_MOUSEMOVE;
                    hover.mouse.x = box.x + 6;
                    hover.mouse.y = box.y + 7;
                    g_vm->_pointer->move(Point16(hover.mouse.x, hover.mouse.y));
                    g_vm->_toolBase->handleMouse(hover, 0);
                    const auto tooltip = CursorMan.pixels;
                    g_vm->_mouseInfo->setText(ui("About"));
                    require(CursorMan.pixels == tooltip, "About tooltip uses the wrong language");
                    for (unsigned closeMode = 0; closeMode < 3; ++closeMode) {
                        bool opened = false;
                        uint32 modalSeed = 0;
                        int ticks = 0;
                        gameFrameHook = [&] {
                            require(++ticks < 90, "About modal timed out");
                            g_vm->_grandMasterFTA->_currentTheme = 0;
                            auto* modal = ModalWindow::_current;
                            if (!modal)
                                return;
                            if (opened) {
                                require(modalSeed == g_vm->_rnd->getSeed(),
                                        "About modal advanced simulation RNG");
                                return;
                            }
                            opened = true;
                            modalSeed = g_vm->_rnd->getSeed();
                            require(modal->getExtent().width == 487 &&
                                        modal->getExtent().height == 260 &&
                                        modal->getExtent().x ==
                                            (displayLayout().screenWidth - 487) / 2,
                                    "About modal is not centered");
                            require(modal->keyTest('\r') && modal->keyTest(ASCII_ESCAPE),
                                    "About close shortcuts missing");
                            if (!closeMode)
                                g_platform->capture(
                                    output / String::format("about-%02u.ppm", cases).c_str());
                            if (closeMode == 2)
                                clickChoice(modal->keyTest(ASCII_ESCAPE), true);
                            else
                                key(closeMode ? SDLK_RETURN : SDLK_ESCAPE);
                        };
                        // Dispatch a real mouse click through the panel system.
                        clickChoice(AboutButton, false);
                        bool waiting = true;
                        auto modalHook = gameFrameHook;
                        gameFrameHook = [&] {
                            modalHook();
                            if (opened && !ModalWindow::_current)
                                waiting = false;
                        };
                        EventLoop(waiting, true);
                        gameFrameHook = nullptr;
                        require(opened && !ModalWindow::_current, "About modal did not close");
                        require(actor == getCenterActorID() && position == centerActorCoords(),
                                "About modal changed simulation state");
                    }
                    ++cases;
                }
    if (originalPanel)
        setControlPanelsToIndividualMode(brother);
    else
        setControlPanelsToTrioMode();
    *g_vm->_calendar = calendar;
    g_vm->_grandMasterFTA->_currentTheme = theme;
    return cases;
}

unsigned fileDialogs(const Path& output) {
    using namespace Saga2;
    unsigned cases = 0;
    for (bool wide : {false, true})
        for (bool sidebar : {false, true}) {
            ConfMan.setBool("widescreen", wide);
            ConfMan.setBool("alternate_sidebar", sidebar);
            requestDisplayModeChange();
            applyPendingDisplayMode();
            for (auto value :
                 {Language::English, Language::Czech, Language::Spanish, Language::French}) {
                setLanguage(value);
                for (int mode : {0, 1}) {
                    int ticks = 0;
                    gameFrameHook = [&] {
                        require(++ticks < 10, "file dialog did not close");
                        if (!ModalWindow::_current)
                            return;
                        g_platform->capture(output / String::format("files-%d-%d-%d-%d.ppm", wide,
                                                                    sidebar, int(value), mode)
                                                         .c_str());
                        key(SDLK_ESCAPE);
                    };
                    require(FileDialog(mode) <= 0, "file dialog cancellation result changed");
                    gameFrameHook = {};
                    ++cases;
                }
            }
        }
    return cases;
}
} // namespace

void configureLocalizationProbe(const Path& output) {
    std::filesystem::create_directories(output);
    auto frame = std::make_shared<int>(0);
    gameFrameHook = [output, frame] {
        if (++*frame != 2)
            return;
        const auto startupLanguage = language();
        const bool startupSubtitles = ConfMan.getBool("subtitles");
        resetTextOverflowCount();
        screenshotHotkey();
        int number = 0;
        for (bool wide : {false, true}) {
            for (bool sidebar : {false, true}) {
                ConfMan.setBool("widescreen", wide);
                ConfMan.setBool("alternate_sidebar", sidebar);
                Saga2::requestDisplayModeChange();
                Saga2::applyPendingDisplayMode();
                for (auto source :
                     {Language::English, Language::Czech, Language::Spanish, Language::French}) {
                    for (bool pregame : {false, true}) {
                        setLanguage(source);
                        const auto target =
                            static_cast<Language>((static_cast<unsigned>(source) + 1) % 4);
                        menuCase(output, pregame, true, target, number++);
                        menuCase(output, pregame, false, target, number++);
                    }
                }
            }
        }
        const auto liveCases = liveOptions(output);
        const auto aboutCases = aboutDialogCases(output);
        portraitPlates(output);
        const auto manaCases = manaTooltips(output);
        const auto nameCases = nameBounds();
        statusMessages();
        speechSaves(output);
        mixedSpeechSaves(output);
        speechVoices(output);
        unsigned documentScreenshots = 0;
        const auto documentPages = documents(output, documentScreenshots);
        const auto placardCases = placards(output);
        const auto fileDialogCases = fileDialogs(output);
        require(textOverflowCount() == 0, "translated menu text overflows");
        setLanguage(Language::Czech);
        std::ofstream(output / "localization.json")
            << "{\"status\":\"passed\",\"menu_cases\":" << number
            << ",\"mana_tooltip_cases\":" << manaCases << ",\"name_tooltip_cases\":" << nameCases
            << ",\"live_options_cases\":" << liveCases << ",\"about_cases\":" << aboutCases
            << ",\"about_close_methods\":3"
            << ",\"text_overflows\":0,\"speech_save_roundtrip\":true,\"mixed_speech_save_"
               "roundtrip\":true,\"voice_variants\":9,"
               "\"radio_clicks\":192,\"status_queue_refresh\":true,\"immediate_language_apply\":"
               "true,"
               "\"same_language_preserves_subtitles\":true,\"modal_screenshots\":192,"
               "\"gameplay_screenshots\":1,\"document_screenshots\":"
            << documentScreenshots
            << ","
               "\"document_spreads\":"
            << documentPages << ",\"placard_cases\":" << placardCases
            << ",\"file_dialog_cases\":" << fileDialogCases << ",\"startup_language\":\""
            << languageCode(startupLanguage)
            << "\",\"startup_subtitles\":" << (startupSubtitles ? "true" : "false") << "}\n";
        Saga2::g_vm->_gameRunning = false;
    };
}
} // namespace Native
