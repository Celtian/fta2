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
#include "saga2/idtypes.h"
#include "saga2/speldefs.h"
#include "saga2/spellbuk.h"
#include "saga2/spelshow.h"
#include "saga2/spelvals.h"
#include "saga2/tilevect.h"
#include "saga2/tileline.h"

namespace Saga2 {
extern WorldMapData *mapList;
extern PlatformHandle platformList;
static int16 prevMapNum;
static StaticTilePoint prevCoords = {(int16)minint16, (int16)minint16, (int16)minint16};
static MetaTilePtr prevMeta;
static bool effectSupportHeight(TileInfo *ti, const StandingTileInfo &sti, const TilePoint &pt,
								const TilePoint &subTile, int16 &supportHeight) {
	int32 subTileTerrain = ti->attrs.testTerrain(calcSubTileMask(subTile.u, subTile.v));
	if (subTileTerrain & kTerrainInsubstantial)
		return false;
	else if (subTileTerrain & kTerrainRaised)
		// calculate height of raised surface
		supportHeight = sti.surfaceHeight + ti->attrs.terrainHeight;
	else if (subTileTerrain & kTerrainWater)
		// calculate depth of water
		supportHeight = sti.surfaceHeight - ti->attrs.terrainHeight;
	else
		// calculate height of unraised surface
		supportHeight =
			sti.surfaceHeight +
			ptHeight(TilePoint(pt.u & kTileUVMask, pt.v & kTileUVMask, 0), ti->attrs.cornerHeight);

	return true;
}

int16 tileNopeHeight(const TilePoint &pt, Effectron *obj, StandingTileInfo *sti = nullptr);

//-----------------------------------------------------------------------
// clone of objectCollision()
GameObject *objectNollision(Effectron *obj, const TilePoint &loc);

blockageType checkNontact(Effectron *obj, const TilePoint &loc, GameObject **blockResultObj) {
	int16 mapNum = obj->getMapNum();
	int32 terrain;
	GameObject *blockObj;

	if (blockResultObj)
		*blockResultObj = nullptr;

	terrain = volumeTerrain(mapNum, loc, obj->brdCall(), obj->hgtCall());

	//  Check for intersection with a wall or obstacle
	if (terrain & kTerrainRaised)
		return kBlockageTerrain;

	//  Check for intersection with slope of the terrain.
	if (((terrain & kTerrainSurface) || (!(terrain & kTerrainWater) && loc.z <= 0)) &&
		loc.z < tileNopeHeight(loc, obj))
		return kBlockageTerrain;

	//  See if object collided with an object
	blockObj = objectNollision(obj, loc);
	if (blockObj) {
		if (blockResultObj)
			*blockResultObj = blockObj;
		return kBlockageObject;
	}

	return kBlockageNone;
}

int16 tileNopeHeight(const TilePoint &pt, Effectron *obj, StandingTileInfo *stiResult) {
	int16 mapNum = obj->getMapNum();

	//  Calculate coordinates of tile, metatile, and subtile
	TilePoint tileCoords = pt >> kTileUVShift, metaCoords = tileCoords >> kPlatShift,
			  origin = metaCoords << kPlatShift, coords = tileCoords - origin,
			  subTile((pt.u >> kSubTileShift) & kSubTileMask,
					  (pt.v >> kSubTileShift) & kSubTileMask, 0);

	MetaTilePtr metaPtr;
	StandingTileInfo highestTile, //  Represents highest tile which is below
								  //  object's base
		lowestTile;				  //  Represents lowest tile at tile position
	int16 supportHeight, highestSupportHeight, lowestSupportHeight;

	{
		//  Look up the metatile on the map.
		metaPtr = prevMeta = mapList[mapNum].lookupMeta(metaCoords);
		prevMapNum = mapNum;
		prevCoords.set(metaCoords.u, metaCoords.v, metaCoords.z);
	}

	if (metaPtr == nullptr)
		return 0L;

	highestTile.surfaceTile = lowestTile.surfaceTile = nullptr;
	highestSupportHeight = -100;
	lowestSupportHeight = 0x7FFF;

	//  Search each platform until we find a tile which is under
	//  the character.

	for (int i = 0; i < kMaxPlatforms; i++) {
		Platform *p;

		if ((p = metaPtr->fetchPlatform(mapNum, i)) == nullptr)
			continue;

		if (!(p->flags & kPlVisible))
			continue;
		TileInfo *ti;
		StandingTileInfo sti;

		//  Get the tile, and its base height
		ti = p->fetchTAGInstance(mapNum, coords, origin, sti);

		if (!ti)
			continue;
		if (!effectSupportHeight(ti, sti, pt, subTile, supportHeight))
			continue;

		//  See if the tile is a potential supporting surface
		if (supportHeight <= pt.z + obj->hgtCall() && supportHeight >= highestSupportHeight &&
			(ti->combinedTerrainMask() & (kTerrainSurface | kTerrainRaised))) {
			highestTile = sti;
			highestSupportHeight = supportHeight;
		} else if (highestTile.surfaceTile == nullptr && supportHeight <= lowestSupportHeight &&
				   (ti->combinedTerrainMask() & (kTerrainSurface | kTerrainRaised))) {
			lowestTile = sti;
			lowestSupportHeight = supportHeight;
		}
	}

	if (highestTile.surfaceTile) {
		if (stiResult)
			*stiResult = highestTile;
		return highestSupportHeight;
	}
	if (lowestTile.surfaceTile) {
		if (stiResult)
			*stiResult = lowestTile;
		return lowestSupportHeight;
	}
	if (stiResult) {
		stiResult->surfaceTile = nullptr;
		stiResult->surfaceTAG = nullptr;
		stiResult->surfaceHeight = 0;
	}
	return 0;
}

GameObject *objectNollision(Effectron *obj, const TilePoint &loc) {
	//    ProtoObj        *proto = obj->proto();
	TileRegion volume;
	GameObject *obstacle = nullptr;

	volume.min.u = loc.u - obj->brdCall();
	volume.min.v = loc.v - obj->brdCall();
	volume.max.u = loc.u + obj->brdCall();
	volume.max.v = loc.v + obj->brdCall();
	volume.min.z = loc.z;
	volume.max.z = loc.z + obj->hgtCall();

	//  Adjust MIN Z for the fact that they can step over obstacles.
	// if ( isActor( obj )) volume.min.z += kMaxStepHeight / 2;

	//  Constructor
	CircularObjectIterator iter(obj->world(), loc, obj->brdCall() + 32);

	for (iter.first(&obstacle); obstacle != nullptr; iter.next(&obstacle)) {
		TilePoint tp = obstacle->getLocation();
		ProtoObj *proto = obstacle->proto();

		// if ( obstacle == obj ) continue;

		if (tp.z < volume.max.z && tp.z + proto->height > volume.min.z &&
			tp.u - proto->crossSection < volume.max.u &&
			tp.u + proto->crossSection > volume.min.u &&
			tp.v - proto->crossSection < volume.max.v &&
			tp.v + proto->crossSection > volume.min.v) {
			return obstacle;
		}
	}
	return nullptr;
}

} // namespace Saga2
