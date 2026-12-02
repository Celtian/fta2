// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "platform/localization.h"
#include "platform/runtime.h"

namespace Saga2 {
class gPanel;
}

namespace Native::LocalizationProbe {
void require(bool condition, const char* message);
void key(SDL_Keycode code);
void setLanguage(Language value);
void screenshotHotkey();
void clickChoice(Saga2::gPanel* choice, bool label);
void menuCase(const Path& output, bool pregame, bool cancel, Language target, int number);
unsigned liveOptions(const Path& output);
unsigned documents(const Path& output, unsigned& screenshots);
unsigned placards(const Path& output);
} // namespace Native::LocalizationProbe
