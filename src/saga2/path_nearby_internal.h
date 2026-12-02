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
#include "saga2/path_terrain.h"
namespace Saga2 {
enum cellStates { cellUnvisited = 0, cellOccupied = (1 << 0), cellVisited = (1 << 1) };

typedef uint8 SimpleCellArray[searchDiameter][searchDiameter];

extern uint16 sTerrainMasks[8];
void spush(const TilePoint &point, int cost, int direction);
void markOccupiedNearbyCells(ObjectID worldID, const TilePoint &startingCoords,
							 const TilePoint &baseCoords, SimpleCellArray &cells);
} // namespace Saga2
