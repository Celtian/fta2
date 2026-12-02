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
 * aint32 with this program; if not, write to the Free Software
 *
 *
 * Based on the original sources
 *   Faery Tale II -- The Halls of the Dead
 *   (c) 1993-1996 The Wyrmkeep Entertainment Co.
 */

#pragma once
#include "saga2/tile.h"
namespace Saga2 {
enum class TerrainHeightWidth { Native16, Cached32 };
struct TerrainSlice {
	int16 mask, minZ, maxZ;
	int raisedTolerance;
	bool sensitive;
	TerrainHeightWidth heightWidth = TerrainHeightWidth::Native16;
};
uint32 queryTileTerrain(TileInfo &tile, int32 height, const TerrainSlice &slice);
} // namespace Saga2
