/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 *
 * Based on the original sources
 *   Faery Tale II -- The Halls of the Dead
 *   (c) 1993-1996 The Wyrmkeep Entertainment Co.
 */

#pragma once
#include "saga2/gdraw.h"
namespace Saga2 {
void DrawChar(gFont *font, int drawchar, int xpos, uint8 *baseline, uint8 color, uint16 destwidth);
void DrawChar3x3Outline(gFont *font, int drawchar, int xpos, uint8 *baseline, uint8 color,
						uint16 destwidth);
void DrawChar5x5Outline(gFont *font, int drawchar, int xpos, uint8 *baseline, uint8 color,
						uint16 destwidth);
} // namespace Saga2
