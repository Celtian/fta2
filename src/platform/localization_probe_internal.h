// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "platform/localization.h"
#include "platform/runtime.h"

namespace Native::LocalizationProbe {
void require(bool condition, const char* message);
void key(SDL_Keycode code);
void setLanguage(Language value);
void screenshotHotkey();
unsigned documents(const Path& output, unsigned& screenshots);
unsigned placards(const Path& output);
} // namespace Native::LocalizationProbe
