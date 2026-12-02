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
#include "saga2/script.h"
#include "saga2/hresmgr.h"
namespace Saga2 {
uint8 *byteAddress(Thread *thread, uint8 **pc);
uint8 *bitAddress(Thread *thread, uint8 **pc, int16 *mask);
uint8 *objectAddress(Thread *thread, uint8 **pc, uint16 &segment, uint16 &offset);
uint8 *builtinObjectAddress(int16 segment, uint16 index);
uint16 *builtinVTableAddress(int16 type, uint8 *address, CallTable **table);
uint8 *segmentAddress(uint16 segment, uint16 offset);
const char *objectName(int16 segment, uint16 offset);
void print_script_name(uint8 *code, const char *description = nullptr);
int16 RRandom(int16 count, int16 range, int16 seed);
extern hResContext *scriptRes;
inline constexpr int initialStackFrameSize = 10;
} // namespace Saga2
