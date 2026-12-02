// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/diagnostics.h"
#include "platform/runtime.h"
#include "platform/screenshots.h"

namespace Native {
static void translateKey(const SDL_Event& ev, Event& out, int modifiers) {
    out.type = EVENT_KEYDOWN;
    out.kbd.flags = modifiers;
    auto k = ev.key.key;
    // SDL keypad keycodes are outside ASCII; share the ordinary digit controls.
    if (k >= SDLK_KP_1 && k <= SDLK_KP_9)
        k = '1' + (k - SDLK_KP_1);
    else if (k == SDLK_KP_0)
        k = '0';
    out.kbd.ascii = k < 128 ? int(k) : 0;
    out.kbd.keycode = out.kbd.ascii;
    if ((out.kbd.flags & KBD_SHIFT) && out.kbd.ascii >= 'a' && out.kbd.ascii <= 'z')
        out.kbd.ascii -= 32;
    static constexpr std::pair<SDL_Keycode, int> specialKeys[] = {
        {SDLK_UP, KEYCODE_UP},         {SDLK_DOWN, KEYCODE_DOWN},
        {SDLK_LEFT, KEYCODE_LEFT},     {SDLK_RIGHT, KEYCODE_RIGHT},
        {SDLK_HOME, KEYCODE_HOME},     {SDLK_END, KEYCODE_END},
        {SDLK_PAGEUP, KEYCODE_PAGEUP}, {SDLK_PAGEDOWN, KEYCODE_PAGEDOWN},
        {SDLK_DELETE, KEYCODE_DELETE},
    };
    for (const auto& [symbol, code] : specialKeys) {
        if (k == symbol) {
            out.kbd.ascii = out.kbd.keycode = code;
            break;
        }
    }
}

bool Platform::translateMouseEvent(const SDL_Event& ev, Event& out) {
    auto p = ev.type == SDL_EVENT_MOUSE_MOTION ? windowToGame(ev.motion.x, ev.motion.y)
                                               : windowToGame(ev.button.x, ev.button.y);
    _mouseX = p.x;
    _mouseY = p.y;
    out.mouse = p;
    if (ev.type == SDL_EVENT_MOUSE_MOTION)
        out.type = EVENT_MOUSEMOVE;
    else if (ev.button.button == SDL_BUTTON_LEFT)
        out.type = ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? EVENT_LBUTTONDOWN : EVENT_LBUTTONUP;
    else if (ev.button.button == SDL_BUTTON_RIGHT)
        out.type = ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? EVENT_RBUTTONDOWN : EVENT_RBUTTONUP;
    else
        return false;
    return true;
}

bool Platform::translateKeyboardEvent(const SDL_Event& ev, Event& out) {
    if (ev.key.key == SDLK_PRINTSCREEN) {
        if (ev.key.repeat)
            return false;
        const auto result =
            saveScreenshot(_presented ? _rgba.data() : nullptr, _screen.w, _screen.h,
                           screenshotBaseDirectory, saves.directory, dataDirectory);
        diagnosticMessage("SCREENSHOT", "path=%s fallback=%d error=%s",
                          result.path.toString().c_str(), result.usedUserDirectory,
                          result.error.c_str());
        out.type = EVENT_SCREENSHOT;
        out.screenshotSaved = !result.path.empty();
        out.screenshotInUserDirectory = result.usedUserDirectory;
        return true;
    }
    if ((ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER) && (ev.key.mod & SDL_KMOD_ALT)) {
        // Consume the shortcut, including repeats, before the game UI.
        if (!ev.key.repeat)
            toggleFullscreen();
        return false;
    }
    translateKey(ev, out, getModifierState());
    return true;
}

bool Platform::pollEvent(Event& out) {
    timers.checkTimers();
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        out = {};
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
            out.type = EVENT_FOCUSLOST;
            return true;
        }
        if (ev.type == SDL_EVENT_WINDOW_RESIZED || ev.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
            refreshMousePosition();
        if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat)
            diagnosticMessage("INPUT", "key=%u modifiers=%u", unsigned(ev.key.key),
                              unsigned(ev.key.mod));
        if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
            diagnosticMessage("INPUT", "button=%u window_position=(%.1f,%.1f)",
                              unsigned(ev.button.button), ev.button.x, ev.button.y);
        if (ev.type == SDL_EVENT_QUIT) {
            diagnosticMessage("INPUT", "Window close requested");
            quitting = true;
            out.type = EVENT_QUIT;
            return true;
        }
        if (ev.type == SDL_EVENT_MOUSE_MOTION || ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
            ev.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            if (!translateMouseEvent(ev, out))
                continue;
            return true;
        }
        if (ev.type == SDL_EVENT_MOUSE_WHEEL) {
            out.type = EVENT_MOUSEWHEEL;
            out.mouse = windowToGame(ev.wheel.mouse_x, ev.wheel.mouse_y);
            out.wheelY = ev.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -ev.wheel.y : ev.wheel.y;
            return true;
        }
        if (ev.type == SDL_EVENT_KEY_DOWN) {
            if (!translateKeyboardEvent(ev, out))
                continue;
            return true;
        }
    }
    return false;
}
} // namespace Native
