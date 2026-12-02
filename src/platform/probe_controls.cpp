// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/smoke_probe_internal.h"
namespace Native::Probe {
void HotKeysProbe::require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(String::format("Hot keys probe: %s", message).c_str());
}

void HotKeysProbe::key(SDL_Keycode code) {
    SDL_Event ev{};
    ev.type = SDL_EVENT_KEY_DOWN;
    ev.key.key = code;
    ev.key.down = true;
    if (!SDL_PushEvent(&ev))
        throw std::runtime_error("Hot keys probe: cannot inject key");
}

void HotKeysProbe::click(Saga2::gPanel* panel) {
    require(panel != nullptr, "missing clickable control");
    auto box = panel->getExtent();
    clickAt(panel->getWindow(), box.x + box.width / 2, box.y + box.height / 2);
}

void HotKeysProbe::clickAt(Saga2::gWindow* target, int localX, int localY) {
    for (auto type :
         {SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_EVENT_MOUSE_BUTTON_UP})
        mouseAt(target, localX, localY, type);
}

void HotKeysProbe::mouseAt(Saga2::gWindow* target, int localX, int localY, SDL_EventType type) {
    auto windowBox = target->getExtent();
    int count = 0;
    auto windows = SDL_GetWindows(&count);
    require(count == 1, "expected one SDL window");
    auto window = windows[0];
    SDL_free(windows);
    float x = 0, y = 0;
    require(SDL_RenderCoordinatesToWindow(SDL_GetRenderer(window), windowBox.x + localX,
                                          windowBox.y + localY, &x, &y),
            "cannot convert click coordinates");
    SDL_Event ev{};
    ev.type = type;
    if (type == SDL_EVENT_MOUSE_MOTION) {
        ev.motion.windowID = SDL_GetWindowID(window);
        ev.motion.x = x;
        ev.motion.y = y;
    } else {
        ev.button.windowID = SDL_GetWindowID(window);
        ev.button.button = SDL_BUTTON_LEFT;
        ev.button.down = type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        ev.button.x = x;
        ev.button.y = y;
    }
    require(SDL_PushEvent(&ev), "cannot inject click");
}

void HotKeysProbe::wheelAt(Saga2::gWindow* target, int localX, int localY, float delta,
                           SDL_MouseWheelDirection direction, float horizontal) {
    auto box = target->getExtent();
    int count = 0;
    auto windows = SDL_GetWindows(&count);
    require(count == 1, "expected one SDL window for wheel input");
    auto window = windows[0];
    SDL_free(windows);
    SDL_Event ev{};
    ev.type = SDL_EVENT_MOUSE_WHEEL;
    ev.wheel.windowID = SDL_GetWindowID(window);
    require(SDL_RenderCoordinatesToWindow(SDL_GetRenderer(window), box.x + localX, box.y + localY,
                                          &ev.wheel.mouse_x, &ev.wheel.mouse_y),
            "cannot convert wheel coordinates");
    ev.wheel.y = delta;
    ev.wheel.x = horizontal;
    ev.wheel.direction = direction;
    require(SDL_PushEvent(&ev), "cannot inject wheel input");
}

void HotKeysProbe::snapshot() {
    auto vm = Saga2::g_vm;
    actor = Saga2::getCenterActorID();
    position = Saga2::centerActorCoords();
    rng = vm->_rnd->getSeed();
    for (int i = 0; i < 3; ++i)
        playerFlags[i] = vm->_playerList[i]->_flags;
    volumes = {ConfMan.getInt("music_volume"), ConfMan.getInt("sfx_volume"),
               ConfMan.getInt("speech_volume")};
    aggression = vm->_autoAggression;
    weapon = vm->_autoWeapon;
    night = vm->_showNight;
    individual = vm->_indivControlsFlag;
    muted = ConfMan.getBool("music_mute");
    subtitles = ConfMan.getBool("subtitles");
}

void HotKeysProbe::unchanged(bool frozenRng) {
    auto vm = Saga2::g_vm;
    auto pos = Saga2::centerActorCoords();
    require(actor == Saga2::getCenterActorID() && pos.u == position.u && pos.v == position.v &&
                pos.z == position.z && (!frozenRng || rng == vm->_rnd->getSeed()),
            String::format("dialog changed state (actor=%u/%u u=%d/%d v=%d/%d z=%d/%d rng=%u/%u)",
                           actor, Saga2::getCenterActorID(), position.u, pos.u, position.v, pos.v,
                           position.z, pos.z, rng, vm->_rnd->getSeed())
                .c_str());
    for (int i = 0; i < 3; ++i)
        require(playerFlags[i] == vm->_playerList[i]->_flags, "help changed party flags");
    require(volumes == std::array<int, 3>{ConfMan.getInt("music_volume"),
                                          ConfMan.getInt("sfx_volume"),
                                          ConfMan.getInt("speech_volume")} &&
                aggression == vm->_autoAggression && weapon == vm->_autoWeapon &&
                night == vm->_showNight && individual == vm->_indivControlsFlag &&
                muted == ConfMan.getBool("music_mute") &&
                subtitles == ConfMan.getBool("subtitles") && subtitles == vm->_speechText,
            "help changed options or allowed gameplay shortcuts");
}

void HotKeysProbe::tick() {
    require(++ticks < 200, "dialog input did not finish");
    auto tool = Saga2::g_vm->_toolBase;
    auto active = tool->topWindow();
    switch (phase) {
    case 0: {
        options = active;
        require(options && options->getExtent().height == Saga2::kOptBoxYSize,
                "Options has wrong size");
        auto button = options->keyTest('H');
        require(button && button->getExtent().width == 121 && button->getExtent().height == 30,
                "Hot Keys button is missing or resized");
        require((options->keyTest('S') != nullptr) == !pregame &&
                    (options->keyTest('N') != nullptr) == pregame,
                "wrong Options variant");
        windowCount =
            size_t(std::distance(tool->bottomWindowIterator(), tool->topWindowIterator()));
        snapshot();
        if (!cycle)
            g_platform->capture(output / (pregame ? "pregame-options.ppm" : "options.ppm"));
        phase = 1;
        key(SDLK_G);
        if (cycle % 2)
            click(button);
        else
            key(SDLK_H);
        break;
    }
    case 1:
        help = active;
        require(help && help != options && help->getExtent().width == 487 &&
                    help->getExtent().height == 336 &&
                    size_t(std::distance(tool->bottomWindowIterator(),
                                         tool->topWindowIterator())) == windowCount + 1,
                "Hot Keys did not open as a separate dialog");
        {
            const auto close = help->keyTest(ASCII_ESCAPE);
            require(close && close->getExtent().y + close->getExtent().height <=
                                 help->getExtent().height - 14,
                    "Hot Keys Close overlaps the bottom decoration");
        }
        unchanged();
        if (!cycle)
            g_platform->capture(output / (pregame ? "pregame-hotkeys.ppm" : "hotkeys.ppm"));
        phase = 2;
        wheelAt(help, 100, 100, -2);
        for (auto code : {SDLK_3, SDLK_A, SDLK_B, SDLK_TAB, SDLK_I, SDLK_S, SDLK_K, SDLK_G, SDLK_M,
                          SDLK_SPACE, SDLK_O})
            key(code);
        break;
    case 2:
        require(active == help, "gameplay shortcuts replaced the help dialog");
        unchanged();
        phase = 3;
        if (cycle % 2)
            click(help->keyTest(ASCII_ESCAPE));
        else
            key(SDLK_ESCAPE);
        break;
    case 3:
        require(active == options &&
                    size_t(std::distance(tool->bottomWindowIterator(),
                                         tool->topWindowIterator())) == windowCount &&
                    Saga2::ModalWindow::_current == options,
                "closing help did not restore Options and modal focus");
        unchanged();
        if (!cycle)
            g_platform->capture(output /
                                (pregame ? "pregame-returned.ppm" : "options-returned.ppm"));
        if (++cycle == 6) {
            phase = 4;
            if (pregame) {
                // This variant has no Resume button; end only the test's requester.
                static_cast<Saga2::requestInfo*>(options->_userData)->running = false;
            } else {
                key(SDLK_ESCAPE);
            }
        } else {
            phase = 0;
        }
        break;
    default:
        break;
    }
}

} // namespace Native::Probe
