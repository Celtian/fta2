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

#include <algorithm>

#include "saga2/saga2.h"
#include "saga2/dispnode.h"
#include "saga2/tile.h"
#include "saga2/motion.h"
#include "saga2/tilemode.h"
#include "saga2/magic.h"
#include "saga2/spellbuk.h"
#include "saga2/contain.h"
#include "saga2/intrface.h"

#include "saga2/motion_internal.h"

namespace Saga2 {
extern uint16 uMaxMasks[4], uMinMasks[4], vMaxMasks[4], vMinMasks[4];
#define VISUAL1 0
void setObjectSurface(GameObject *obj, StandingTileInfo &sti) {
	ActiveItemID tagID = sti.surfaceTAG != nullptr ? sti.surfaceTAG->thisID() : NoActiveItem;

	if (!(sti.surfaceRef.flags & kTrTileSensitive))
		tagID = NoActiveItem;

	if (obj->_data.currentTAG != tagID) {
		ObjectID objID = obj->thisID(), enactorID = isActor(objID) ? objID : Nothing;

		if (obj->_data.currentTAG != NoActiveItem) {
			ActiveItem *oldTAG = ActiveItem::activeItemAddress(obj->_data.currentTAG);

			oldTAG->release(enactorID, objID);

			obj->_data.currentTAG = NoActiveItem;
		}

		if (tagID != NoActiveItem) {
			if (sti.surfaceTAG->trigger(enactorID, objID))
				obj->_data.currentTAG = tagID;
		}
	}
}

//  Special code to avoid actors sticking in walls, which occasionally
//  happens due to the point-sampled nature of the environment.

bool unstickObject(GameObject *obj) {
	assert(isObject(obj) || isActor(obj));

	TilePoint pos;
	int16 mapNum;
	bool outside;

	mapNum = obj->getMapNum();
	outside = objRoofID(obj, mapNum, obj->getLocation()) == 0;

	if (checkBlocked(obj, obj->getLocation()) == kBlockageNone)
		return false;

#if 1
#if DEBUG
	WriteStatusF(9, "Unsticking");
#endif
	//  A stochastic unsticker, written by Talin
	//  Basically, it tightens the constraints each time a solution
	//  is found.
	int32 radius = 256;
	int16 objZ = obj->getLocation().z;
	TilePoint bestPos;

	for (int tries = 128; tries >= 0; tries--) {
		int32 dx = g_vm->_rnd->getRandomNumber(radius * 2) - radius,
			  dy = g_vm->_rnd->getRandomNumber(radius * 2) - radius,
			  dz = g_vm->_rnd->getRandomNumber(radius * 2) - radius;
		int16 tHeight;

		//  Compute the actual _data.location of the new point
		pos = obj->getLocation() + TilePoint(dx, dy, dz);

		//  Get the surface height at that point
		tHeight = tileSlopeHeight(pos, obj);

		//  If the surface height is too far away from the sample
		//  height, then ignore it.
		if (tHeight > pos.z + kMaxStepHeight || tHeight < pos.z - kMaxStepHeight * 4)
			continue;

		//  Recompute the coordinate
		dz = tHeight - objZ;

		//  If under the same roof, and no blockages...

		if (!(outside == (objRoofID(obj, mapNum, pos) == 0) &&
			  checkBlocked(obj, pos) == kBlockageNone))
			continue;

		int32 newRadius;

		//  Then this is the best one found so far.

		//  Set new radius to maximum of abs of the 3 coords, minus 1
		//  (Because we want solution to converge faster)
		newRadius = MAX(MAX(ABS(dx), ABS(dy)), ABS(dz)) - 1;
		if (newRadius < radius) {
			radius = newRadius;

			//  Each time radius gets reduced, we try a few more times
			//  to find a better solution.
			tries = radius * 2 + 8;
		}

		pos.z = tHeight;
		bestPos = pos;
	}

	if (radius < 128) {
#if DEBUG
		WriteStatusF(9, "Unstick Dist: %d", radius);
#endif
		obj->move(bestPos);
		return true;
	}

#else
	for (dist = 4; dist < 64; dist += 4) {
		int level;

		for (level = 0; level < dist / 2; level++) {
			bool up = (level & 1) == 0;

			height = 8 * (up ? level >> 1 : -1 - (level >> 1));

			for (dir = 0; dir < 8; dir++) {
				pos = obj->getLocation() + (dirTable[dir] * dist);
				pos.z += height;

				if (outside == (objRoofID(obj, mapNum, pos) == 0) &&
					checkBlocked(obj, pos) == kBlockageNone) {
					int16 tHeight;

					tHeight = tileSlopeHeight(pos, obj);
					if (tHeight <= pos.z + kMaxStepHeight &&
						tHeight >= pos.z - kMaxStepHeight * 4) {
						pos.z = tHeight;
						obj->move(pos);
						return true;
					}
				}
			}
		}
	}
#endif
#if DEBUG
	WriteStatusF(9, "Unstick Failed!");
#endif
	return true;
}

bool checkLadder(Actor *a, const TilePoint &loc) {
	TileRegion actorTileReg;
	uint8 crossSection = a->proto()->crossSection, height = a->proto()->height;
	int16 mapNum = a->getMapNum();
	TileInfo *ti;
	TilePoint tileLoc;
	StandingTileInfo sti = {nullptr, nullptr, {0, 0, 0}, 0};

	actorTileReg.min.u = (loc.u - crossSection) >> kTileUVShift;
	actorTileReg.min.v = (loc.v - crossSection) >> kTileUVShift;
	actorTileReg.max.u = (loc.u + crossSection + kTileUVMask) >> kTileUVShift;
	actorTileReg.max.v = (loc.v + crossSection + kTileUVMask) >> kTileUVShift;
	actorTileReg.min.z = actorTileReg.max.z = 0;

	TileIterator iter(mapNum, actorTileReg);

	for (ti = iter.first(&tileLoc, &sti); ti != nullptr; ti = iter.next(&tileLoc, &sti)) {
		if (!(ti->combinedTerrainMask() & kTerrainLadder))
			continue;

		if (sti.surfaceHeight + ti->attrs.terrainHeight < loc.z ||
			sti.surfaceHeight > loc.z + height)
			continue;

		uint16 footPrintMask = 0xFFFF, ladderMask;
		TilePoint subTileLoc(tileLoc.u << kTileSubShift, tileLoc.v << kTileSubShift, 0);
		TileRegion actorSubTileReg;

		actorSubTileReg.min.u = (loc.u - crossSection) >> kSubTileShift;
		actorSubTileReg.min.v = (loc.v - crossSection) >> kSubTileShift;
		actorSubTileReg.max.u = (loc.u + crossSection + kSubTileMask) >> kSubTileShift;
		actorSubTileReg.max.v = (loc.v + crossSection + kSubTileMask) >> kSubTileShift;

		if (actorSubTileReg.min.u >= subTileLoc.u)
			footPrintMask &= uMinMasks[actorSubTileReg.min.u - subTileLoc.u];

		if (actorSubTileReg.min.v >= subTileLoc.v)
			footPrintMask &= vMinMasks[actorSubTileReg.min.v - subTileLoc.v];

		if (actorSubTileReg.max.u < subTileLoc.u + kTileSubSize)
			footPrintMask &= uMaxMasks[actorSubTileReg.max.u - subTileLoc.u];

		if (actorSubTileReg.max.v < subTileLoc.v + kTileSubSize)
			footPrintMask &= vMaxMasks[actorSubTileReg.max.v - subTileLoc.v];

		ladderMask =
			ti->attrs.fgdTerrain == kTerrNumLadder ? ti->attrs.terrainMask : ~ti->attrs.terrainMask;

		if (footPrintMask & ladderMask) {
			if (!(~ladderMask & 0xF000)) {
				a->_currentFacing = 7;
				a->move(TilePoint((tileLoc.u << kTileUVShift) + kTileUVSize - crossSection,
								  (tileLoc.v << kTileUVShift) + kTileUVSize / 2, loc.z));
			} else if (!(~ladderMask & 0x000F)) {
				a->_currentFacing = 3;
				a->move(TilePoint((tileLoc.u << kTileUVShift) + crossSection,
								  (tileLoc.v << kTileUVShift) + kTileUVSize / 2, loc.z));
			} else if (!(~ladderMask & 0x8888)) {
				a->_currentFacing = 1;
				a->move(TilePoint((tileLoc.u << kTileUVShift) + kTileUVSize / 2,
								  (tileLoc.v << kTileUVShift) + kTileUVSize - crossSection, loc.z));
			} else {
				a->_currentFacing = 3;
				a->move(TilePoint((tileLoc.u << kTileUVShift) + kTileUVSize / 2,
								  (tileLoc.v << kTileUVShift) + crossSection, loc.z));
			}

			if (loc.z < tileSlopeHeight(a->getLocation(), a) + kMaxStepHeight)
				MotionTask::upLadder(*a);
			else
				MotionTask::downLadder(*a);

			return true;
		}
	}

	return false;
}

} // namespace Saga2
