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
void clickChoice(Saga2::gPanel* choice, bool label) {
    const auto row = choice->getExtent();
    const auto windowBox = choice->getWindow()->getExtent();
    int count = 0;
    auto windows = SDL_GetWindows(&count);
    require(count == 1, "expected one SDL window");
    auto window = windows[0];
    SDL_free(windows);
    float x = 0, y = 0;
    require(SDL_RenderCoordinatesToWindow(SDL_GetRenderer(window),
                                          windowBox.x + row.x + (label ? 45 : 8),
                                          windowBox.y + row.y + 8, &x, &y),
            "cannot convert radio coordinates");
    for (auto type :
         {SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_EVENT_MOUSE_BUTTON_UP}) {
        SDL_Event event{};
        event.type = type;
        if (type == SDL_EVENT_MOUSE_MOTION) {
            event.motion.windowID = SDL_GetWindowID(window);
            event.motion.x = x;
            event.motion.y = y;
        } else {
            event.button.windowID = SDL_GetWindowID(window);
            event.button.button = SDL_BUTTON_LEFT;
            event.button.down = type == SDL_EVENT_MOUSE_BUTTON_DOWN;
            event.button.x = x;
            event.button.y = y;
        }
        require(SDL_PushEvent(&event), "cannot inject radio click");
    }
}

void requireSingleSelectedLanguage(Saga2::gWindow* window) {
    unsigned selectedCount = 0;
    for (auto shortcut : {SDLK_E, SDLK_C, SDLK_S, SDLK_F}) {
        auto* choice = window->keyTest(std::toupper(shortcut));
        require(choice, "language choice missing");
        selectedCount += choice->isSelected();
    }
    require(selectedCount == 1, "language group does not have exactly one selected radio");
}

static void checkRadioSelectionCount(Saga2::gWindow* window) {
    unsigned count = 0;
    for (auto shortcut : {SDLK_E, SDLK_C, SDLK_S, SDLK_F})
        count += window->keyTest(std::toupper(shortcut))->isSelected();
    require(count == 1, "radio selection changed the number of selected languages");
}

static void requireOtherPreferences(const std::array<int, 3>& volumes,
                                    const std::array<bool, 3>& settings) {
    require(ConfMan.getInt("sfx_volume") == volumes[0] &&
                ConfMan.getInt("speech_volume") == volumes[1] &&
                ConfMan.getInt("music_volume") == volumes[2] &&
                ConfMan.getBool("widescreen") == settings[0] &&
                ConfMan.getBool("alternate_sidebar") == settings[1] &&
                ConfMan.getBool("show_game_time") == settings[2],
            "Apply changed other preferences");
}

struct LanguageMenuCase {
    bool pregame, cancel;
    Language target;
    int number;
};
class LanguageMenuProbe {
    const Path& output;
    bool pregame, cancel;
    Language target;
    int number;
    Language before = language();
    const std::array<int, 3> volumes = {ConfMan.getInt("sfx_volume"),
                                        ConfMan.getInt("speech_volume"),
                                        ConfMan.getInt("music_volume")};
    const std::array<bool, 3> settings = {ConfMan.getBool("widescreen"),
                                          ConfMan.getBool("alternate_sidebar"),
                                          ConfMan.getBool("show_game_time")};
    Language otherLanguage;
    const std::array<SDL_Keycode, 4> shortcuts = {SDLK_E, SDLK_C, SDLK_S, SDLK_F};
    SDL_Keycode targetKey, otherKey;
    bool subtitlesBeforeSameApply = false;
    int phase = 0, ticks = 0, dispatchDelay = 0;
    Saga2::ModalWindow *options = nullptr, *child = nullptr;
    Saga2::gPanel *selected = nullptr, *other = nullptr;
    void checkSelection(bool targetSelected) {
        checkRadioSelectionCount(selected->getWindow());
        require(selected->isSelected() == targetSelected && other->isSelected() != targetSelected,
                String::format("radio case=%d phase=%d expected=%d selected=%d other=%d", number,
                               phase, targetSelected, selected->isSelected(), other->isSelected())
                    .c_str());
    }
    void openLanguageChoices(Saga2::ModalWindow* modal) {
        using namespace Saga2;
        child = modal;
        require(child->getExtent().width == 487 && child->getExtent().height == 200,
                "language dialog is not compact");
        requireSingleSelectedLanguage(modal);
        require(modal->keyTest('\r')->getExtent().y == 140 &&
                    modal->keyTest(ASCII_ESCAPE)->getExtent().y == 140,
                "language confirmation buttons were not moved");
        selected = modal->keyTest(std::toupper(targetKey));
        other = modal->keyTest(std::toupper(otherKey));
        checkSelection(before == target);
        key(targetKey);
        phase = 2;
    }

    void chooseLanguage(Saga2::ModalWindow* modal) {
        using namespace Saga2;
        switch (phase) {
        case 0:
            options = modal;
            require(modal->keyTest('J'), "language button missing");
            g_platform->capture(output / String::format("options-%02d.ppm", number).c_str());
            key(SDLK_J);
            phase = 1;
            break;
        case 1: {
            if (modal == options)
                return;
            openLanguageChoices(modal);
            break;
        }
        case 2:
            require(modal == child && language() == before, "selection applied prematurely");
            checkSelection(true);
            clickChoice(other, true);
            phase = 3;
            break;
        case 3:
            checkSelection(false);
            clickChoice(selected, false);
            phase = 4;
            break;
        case 4:
            checkSelection(true);
            clickChoice(selected, true);
            phase = 5;
            break;
        case 5:
            checkSelection(true);
            key(otherKey);
            phase = 6;
            break;
        case 6:
            checkSelection(false);
            key(targetKey);
            phase = 7;
            break;
        case 7:
            checkSelection(true);
            require(modal == child && language() == before, "radio clicks applied prematurely");
            g_platform->capture(output / String::format("language-%02d.ppm", number).c_str());
            g_platform->updateScreen();
            key(SDLK_PRINTSCREEN);
            key(cancel ? SDLK_ESCAPE : SDLK_RETURN);
            phase = 8;
            break;
        default:
            break;
        }
    }
    void checkAppliedLanguage(Saga2::gWindow* modal) {
        using namespace Saga2;
        if (modal != options)
            return;
        require(language() == (cancel ? before : target),
                "Apply did not change language immediately");
        require(ModalWindow::_current == options, "Apply replaced the Options window");
        requireOtherPreferences(volumes, settings);
        require(
            !strcmp(static_cast<GfxCompImage*>(modal->keyTest('J'))->caption(),
                    ui("Language...")) &&
                !strcmp(static_cast<GfxCompImage*>(modal->keyTest('C'))->caption(), ui("Credits")),
            "Open Options captions were not refreshed");
        require(speechTextBtn->isSelected() == g_vm->_speechText, "Subtitle checkbox is stale");
        if (!cancel && before != target && target != Language::English)
            require(g_vm->_speechText,
                    "Entering a translated language did not enable subtitles immediately");
        g_platform->capture(output / String::format("options-applied-%02d.ppm", number).c_str());
        g_platform->updateScreen();
        key(SDLK_PRINTSCREEN);
        if (!cancel) {
            // A later user choice to hide subtitles must survive Apply of the active language.
            if (g_vm->_speechText)
                clickChoice(speechTextBtn, false);
            subtitlesBeforeSameApply = false;
            key(SDLK_J);
            phase = 12;
            return;
        }
        key(SDLK_H);
        phase = 9;
    }
    void confirmLanguage(Saga2::gWindow* modal) {
        using namespace Saga2;
        switch (phase) {
        case 8:
            checkAppliedLanguage(modal);
            break;
        case 9:
            if (modal == options)
                return;
            g_platform->capture(output / String::format("hotkeys-%02d.ppm", number).c_str());
            g_platform->updateScreen();
            key(SDLK_PRINTSCREEN);
            key(SDLK_ESCAPE);
            phase = 10;
            break;
        case 10:
            if (modal != options)
                return;
            phase = 11;
            if (pregame)
                static_cast<requestInfo*>(modal->_userData)->running = false;
            else
                key(SDLK_ESCAPE);
            break;
        case 12:
            if (modal == options)
                return;
            require(language() == target && g_vm->_speechText == subtitlesBeforeSameApply,
                    "User subtitle choice was not retained");
            key(SDLK_RETURN);
            phase = 13;
            break;
        case 13:
            if (modal != options)
                return;
            require(language() == target && g_vm->_speechText == subtitlesBeforeSameApply &&
                        speechTextBtn->isSelected() == subtitlesBeforeSameApply,
                    "Applying the active language reset subtitles");
            key(SDLK_H);
            phase = 9;
            break;
        default:
            break;
        }
    }
    void tick() {
        using namespace Saga2;

        require(++ticks < 150, "modal navigation timed out");
        // SDL may finish the current polling batch before delivering an injected event.
        if (dispatchDelay-- > 0)
            return;
        dispatchDelay = 1;
        auto* modal = ModalWindow::_current;
        if (!modal)
            return;
        if (phase < 8)
            chooseLanguage(modal);
        else
            confirmLanguage(modal);
    }

  public:
    LanguageMenuProbe(const Path& destination, LanguageMenuCase test)
        : output(destination), pregame(test.pregame), cancel(test.cancel), target(test.target),
          number(test.number), otherLanguage(before != target              ? before
                                             : target == Language::English ? Language::Czech
                                                                           : Language::English),
          targetKey(shortcuts[static_cast<size_t>(target)]),
          otherKey(shortcuts[static_cast<size_t>(otherLanguage)]) {}
    void run() {
        using namespace Saga2;
        gameFrameHook = [this] { tick(); };

        OptionsDialog(pregame);
        gameFrameHook = {};
        require(phase == 11 && !ModalWindow::_current, "Options did not restore modal focus");
        if (GameMode::_newmodeFlag)
            GameMode::update();
        applyPendingLanguage();
        g_vm->syncSoundSettings();
        require(language() == (cancel ? before : target),
                String::format("confirm/cancel case=%d cancel=%d before=%d target=%d actual=%d",
                               number, cancel, int(before), int(target), int(language()))
                    .c_str());
        if (!cancel)
            require(!g_vm->_speechText, "Closing Options reset the later subtitle choice");
        reDrawScreen();
    }
};
void menuCase(const Path& output, bool pregame, bool cancel, Language target, int number) {
    LanguageMenuProbe(output, {pregame, cancel, target, number}).run();
}

struct LiveToggleSettings {
    bool clock, night, aggression, weapon, speech, pregame;
    unsigned cases;
};
static void pressLiveControl(Saga2::gWindow* options, int x, int y) {
    auto* control = options->hitTest(Saga2::Point16(x, y));
    require(control, "live setting control missing");
    clickChoice(control, false);
}
static void verifyNightPalette(const Path& output, int phase, unsigned cases) {
    using namespace Saga2;
    gPalette expected, actual;
    g_vm->_pal->createPalette(&expected, g_vm->_pal->_midnightPalette, g_vm->_pal->_noonPalette,
                              g_vm->_calendar->lightLevel(MAX_LIGHT), MAX_LIGHT);
    g_vm->_pal->getCurrentPalette(&actual);
    require(!memcmp(&expected, &actual, sizeof(expected)),
            "Night palette did not apply in open Options");
    if (phase == 11)
        g_platform->capture(output /
                            String::format("live-options-%02u-night.ppm", cases).c_str());
}

static void verifyLiveToggles(const Path& output, Saga2::gWindow* options, int phase,
                              const LiveToggleSettings& state) {
    using namespace Saga2;
    if (phase < 9 || phase > 18)
        return;
    const int setting = (phase - 9) / 2;
    const bool current[] = {g_vm->_showGameTime, g_vm->_showNight, g_vm->_autoAggression,
                            g_vm->_autoWeapon, g_vm->_speechText};
    const bool original[] = {state.clock, state.night, state.aggression, state.weapon,
                             state.speech};
    const char* messages[] = {"game clock did not apply in open Options", "Night did not toggle",
                              "auto-aggression did not apply immediately",
                              "auto-weapon did not apply immediately",
                              "subtitles did not apply immediately"};
    require(current[setting] == (phase % 2 ? !original[setting] : original[setting]),
            messages[setting]);
    if (setting == 1)
        verifyNightPalette(output, phase, state.cases);
    if (phase == 18) {
        if (state.pregame)
            static_cast<requestInfo*>(options->_userData)->running = false;
        else
            key(SDLK_ESCAPE);
        return;
    }
    const Point16 next[] = {{223, 191}, {23, 214}, {23, 214}, {23, 145}, {23, 145},
                            {23, 168},  {23, 168}, {23, 191}, {23, 191}};
    const auto point = next[phase - 9];
    pressLiveControl(options, point.x, point.y);
}

struct LiveLayout {
    bool wide;
    bool sidebar;
    unsigned cases;
    Saga2::ContainerNode& floating;
    Saga2::gWindow& inventory;
};

static void verifyLiveWidth(const Path& output, Saga2::gWindow* options, int phase,
                            const LiveLayout& layout) {
    using namespace Saga2;
    const bool selected = phase % 2 ? !layout.wide : layout.wide;
    require((activeDisplayMode == DisplayMode::Widescreen) == selected &&
                g_platform->getWidth() == (selected ? 854 : 640),
            "Widescreen did not apply in open Options");
    require(options->getExtent().x == (g_platform->getWidth() - 487) / 2,
            "live Options is not centered");
    require(layout.floating.getWindow() == &layout.inventory &&
                layout.inventory.getExtent().x + layout.inventory.getExtent().width <=
                    g_platform->getWidth(),
            "floating inventory was lost or clipped");
    if (phase < 6)
        pressLiveControl(options, 223, 145);
    else {
        g_platform->capture(output /
                            String::format("live-options-%02u-width.ppm", layout.cases).c_str());
        pressLiveControl(options, 223, 168);
    }
}

static void verifyLiveLayout(const Path& output, Saga2::ModalWindow* options, int phase,
                             const LiveLayout& layout) {
    using namespace Saga2;
    if (phase == 0) {
        pressLiveControl(options, 223, 145);
        return;
    }
    if (phase <= 6) {
        verifyLiveWidth(output, options, phase, layout);
        return;
    }
    const bool selected = phase == 7 ? !layout.sidebar : layout.sidebar;
    require(menConBtn->getExtent().width == (selected ? 28 : 44),
            "sidebar did not apply in open Options");
    pressLiveControl(options, 223, phase == 7 ? 168 : 191);
}

static void prepareLiveOptions(bool wide, bool sidebar, Language source, bool individual) {
    using namespace Saga2;
    if (GameMode::_newmodeFlag)
        GameMode::update();
    setLanguage(source);
    ConfMan.setBool("widescreen", wide);
    ConfMan.setBool("alternate_sidebar", sidebar);
    requestDisplayModeChange();
    applyPendingDisplayMode();
    if (individual)
        setControlPanelsToIndividualMode(0);
    else
        setControlPanelsToTrioMode();
}

static void liveOptionsCase(const Path& output, bool wide, bool sidebar, Language source,
                            bool pregame, bool individual, unsigned& cases) {
    using namespace Saga2;

    prepareLiveOptions(wide, sidebar, source, individual);
    ContainerNode floating(*g_vm->_cnm, getCenterActorID(), ContainerNode::kMentalType);
    floating.show();
    auto* inventory = floating.getWindow();
    inventory->setExtent(Rect16(wide ? 680 : 400, 180, 158, 215));
    const auto actor = getCenterActorID();
    const auto position = centerActorCoords();
    const auto seed = g_vm->_rnd->getSeed();
    const bool night = g_vm->_showNight, aggression = g_vm->_autoAggression;
    const bool weapon = g_vm->_autoWeapon, clock = g_vm->_showGameTime;
    const auto speech = g_vm->_speechText;
    const std::array<int, 3> volumes = {ConfMan.getInt("sfx_volume"),
                                        ConfMan.getInt("speech_volume"),
                                        ConfMan.getInt("music_volume")};
    int phase = 0, ticks = 0, delay = 0;
    ModalWindow* options = nullptr;
    gameFrameHook = [&] {
        require(++ticks < 120, "live Options timed out");
        // Map redraws can rediscover the terrain's ambient theme.
        g_vm->_grandMasterFTA->_currentTheme = 0;
        if (delay-- > 0)
            return;
        delay = 1;
        auto* modal = ModalWindow::_current;
        if (!modal)
            return;
        if (!options)
            options = modal;
        require(options == modal, "live setting replaced Options");
        require(actor == getCenterActorID() && position == centerActorCoords() &&
                    seed == g_vm->_rnd->getSeed(),
                String::format("live setting changed simulation: case=%u phase=%d "
                               "actor=%u/%u rng=%u/%u position=%d,%d/%d,%d",
                               cases, phase, actor, getCenterActorID(), seed, g_vm->_rnd->getSeed(),
                               position.u, position.v, centerActorCoords().u, centerActorCoords().v)
                    .c_str());
        require(volumes == std::array<int, 3>{ConfMan.getInt("sfx_volume"),
                                              ConfMan.getInt("speech_volume"),
                                              ConfMan.getInt("music_volume")},
                "display setting reset sliders");
        if (phase <= 8) {
            verifyLiveLayout(output, options, phase, {wide, sidebar, cases, floating, *inventory});
        } else {
            verifyLiveToggles(output, options, phase,
                              {clock, night, aggression, weapon, speech, pregame, cases});
        }
        ++phase;
    };
    OptionsDialog(pregame);
    gameFrameHook = {};
    require(phase == 19 && !ModalWindow::_current, "live Options did not close");
    require(ConfMan.getBool("widescreen") == wide &&
                ConfMan.getBool("alternate_sidebar") == sidebar && g_vm->_showGameTime == clock,
            "closing Options reverted a setting");
    ++cases;
}

unsigned liveOptions(const Path& output) {
    using namespace Saga2;
    const auto calendar = *g_vm->_calendar;
    const bool originalPanel = g_vm->_indivControlsFlag;
    const bool subtitles = g_vm->_speechText;
    // Isolate display changes from the existing timed ambient-sound RNG draws.
    const auto theme = g_vm->_grandMasterFTA->_currentTheme;
    g_vm->_grandMasterFTA->_currentTheme = 0;
    g_vm->_calendar->_hour = g_vm->_calendar->_frameInHour = 0;
    unsigned cases = 0;
    for (bool wide : {false, true})
        for (bool sidebar : {false, true})
            for (auto source :
                 {Language::English, Language::Czech, Language::Spanish, Language::French})
                for (bool pregame : {false, true})
                    for (bool individual : {false, true}) {
                        liveOptionsCase(output, wide, sidebar, source, pregame, individual, cases);
                    }
    *g_vm->_calendar = calendar;
    g_vm->_grandMasterFTA->_currentTheme = theme;
    g_vm->_speechText = subtitles;
    ConfMan.setBool("subtitles", subtitles);
    if (originalPanel)
        setControlPanelsToIndividualMode(0);
    else
        setControlPanelsToTrioMode();
    return cases;
}

} // namespace Native::LocalizationProbe
