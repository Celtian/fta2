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

#include "saga2/saga2.h"
#include "saga2/terrain_volume.h"
namespace Saga2 {
namespace {
struct TileHeightRange {
	int32 min, max;
};
template <class Height> TileHeightRange tileHeightRange(TileInfo &tile, int32 height) {
	Height min = height, max = height;
	const int32 terrain = tile.combinedTerrainMask();
	if (terrain & kTerrainRaised)
		max += tile.attrs.terrainHeight;
	if (terrain & kTerrainWater)
		min -= tile.attrs.terrainHeight;
	return {min, max};
}
uint32 supportingTerrain(uint32 terrain, bool aboveRaised) {
	return aboveRaised && (terrain & kTerrainSupportingRaised) ? kTerrainNormal : terrain;
}
uint32 maskedTerrain(TileInfo &tile, const TerrainSlice &slice, bool aboveRaised) {
	uint32 result = slice.sensitive ? kTerrainActive : 0;
	const uint32 foreground = supportingTerrain(1 << tile.attrs.fgdTerrain, aboveRaised);
	const uint32 background = supportingTerrain(1 << tile.attrs.bgdTerrain, aboveRaised);
	if (slice.mask & tile.attrs.terrainMask)
		result |= foreground;
	if (slice.mask & ~tile.attrs.terrainMask)
		result |= background;
	return result;
}
} // namespace
uint32 queryTileTerrain(TileInfo &tile, int32 height, const TerrainSlice &slice) {
	const auto range = slice.heightWidth == TerrainHeightWidth::Native16
						   ? tileHeightRange<int16>(tile, height)
						   : tileHeightRange<int32>(tile, height);
	if (!(range.min < slice.maxZ && range.max >= slice.minZ))
		return 0;
	uint32 result = maskedTerrain(tile, slice, slice.minZ + slice.raisedTolerance >= range.max);
	// Catwalks and other bottomless surfaces block actors farther below them.
	if ((result & kTerrainSolidSurface) && height > slice.minZ + kMaxStepHeight)
		result |= kTerrainStone;
	return result;
}
} // namespace Saga2
