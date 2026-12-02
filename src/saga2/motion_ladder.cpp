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
#define VISUAL1 0
bool unstickObject(GameObject *obj);
int32 currentGamePerformance();
extern bool interruptableMotionsPaused;
extern uint16 uMaxMasks[4], uMinMasks[4], vMaxMasks[4], vMinMasks[4];
extern SpellStuff *spellBook;

void MotionTask::upLadderAction() {
	Actor *a = (Actor *)_object;

	if (_flags & kMfReset) {
		a->setAction(kActionClimbLadder, kAnimateRepeat);
		_flags &= ~kMfReset;
	} else {
		TilePoint loc = a->getLocation();
		uint8 crossSection = a->proto()->crossSection, height = a->proto()->height;
		int16 mapNum = a->getMapNum();
		TileRegion actorTileReg;
		TileInfo *ti;
		TilePoint tileLoc;
		StandingTileInfo sti = {nullptr, nullptr, {0, 0, 0}, 0};

		loc.z += 6;

		//  Determine the tile region which the actor overlays
		actorTileReg.min.u = (loc.u - crossSection) >> kTileUVShift;
		actorTileReg.min.v = (loc.v - crossSection) >> kTileUVShift;
		actorTileReg.max.u = (loc.u + crossSection + kTileUVMask) >> kTileUVShift;
		actorTileReg.max.v = (loc.v + crossSection + kTileUVMask) >> kTileUVShift;
		actorTileReg.min.z = actorTileReg.max.z = 0;

		TileIterator iter(mapNum, actorTileReg);

		//  Iterate through all the tiles in the actor's tile region
		for (ti = iter.first(&tileLoc, &sti); ti != nullptr; ti = iter.next(&tileLoc, &sti)) {
			if (!(ti->combinedTerrainMask() & kTerrainLadder))
				continue;

			if (sti.surfaceHeight + ti->attrs.terrainHeight <= loc.z + height ||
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

			ladderMask = ti->attrs.fgdTerrain == kTerrNumLadder ? ti->attrs.terrainMask
			                                                    : ~ti->attrs.terrainMask;

			if (footPrintMask & ladderMask) {
				a->nextAnimationFrame();
				a->move(loc);
				return;
			}
		}

		TilePoint newLoc;

		newLoc = loc + incDirTable[a->_currentFacing] * crossSection * 2;
		newLoc.z = tileSlopeHeight(newLoc, a);

		if (!checkBlocked(a, newLoc))
			a->move(newLoc);
		else {
			newLoc = loc + incDirTable[(a->_currentFacing - 2) & 7] * crossSection * 2;
			newLoc.z = tileSlopeHeight(newLoc, a);

			if (!checkBlocked(a, newLoc))
				a->move(newLoc);
			else {
				newLoc = loc + incDirTable[(a->_currentFacing + 2) & 7] * crossSection * 2;
				newLoc.z = tileSlopeHeight(newLoc, a);

				if (!checkBlocked(a, newLoc))
					a->move(newLoc);
				else {
					newLoc = loc + incDirTable[a->_currentFacing] * crossSection * 2;
					newLoc.z = tileSlopeHeight(newLoc, a);
					a->move(newLoc);
					unstickObject(a);
				}
			}
		}

		a->setAction(kActionStand, 0);

		remove();
	}
}

//-----------------------------------------------------------------------
//	Climb down a ladder

void MotionTask::downLadderAction() {
	Actor *a = (Actor *)_object;

	if (_flags & kMfReset) {
		a->setAction(kActionClimbLadder, kAnimateRepeat | kAnimateReverse);
		_flags &= ~kMfReset;
	} else {
		TilePoint loc = a->getLocation();
		uint8 crossSection = a->proto()->crossSection;
		int16 mapNum = a->getMapNum();
		TileRegion actorTileReg;
		TileInfo *ti;
		TilePoint tileLoc;
		StandingTileInfo sti = {nullptr, nullptr, {0, 0, 0}, 0};

		loc.z -= 6;

		actorTileReg.min.u = (loc.u - crossSection) >> kTileUVShift;
		actorTileReg.min.v = (loc.v - crossSection) >> kTileUVShift;
		actorTileReg.max.u = (loc.u + crossSection + kTileUVMask) >> kTileUVShift;
		actorTileReg.max.v = (loc.v + crossSection + kTileUVMask) >> kTileUVShift;
		actorTileReg.min.z = actorTileReg.max.z = 0;

		TileIterator iter(mapNum, actorTileReg);

		for (ti = iter.first(&tileLoc, &sti); ti != nullptr; ti = iter.next(&tileLoc, &sti)) {
			if (!(ti->combinedTerrainMask() & kTerrainLadder))
				continue;

			if (sti.surfaceHeight + ti->attrs.terrainHeight <= loc.z || sti.surfaceHeight > loc.z)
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

			ladderMask = ti->attrs.fgdTerrain == kTerrNumLadder ? ti->attrs.terrainMask
			                                                    : ~ti->attrs.terrainMask;

			if (footPrintMask & ladderMask) {
				a->nextAnimationFrame();
				a->move(loc);
				return;
			}
		}

		TilePoint newLoc;

		newLoc = loc - incDirTable[a->_currentFacing] * kTileUVSize;
		newLoc.z = tileSlopeHeight(newLoc, a);

		if (!checkBlocked(a, newLoc))
			a->move(newLoc);
		else {
			newLoc = loc - incDirTable[(a->_currentFacing - 2) & 7] * kTileUVSize;
			newLoc.z = tileSlopeHeight(newLoc, a);

			if (!checkBlocked(a, newLoc))
				a->move(newLoc);
			else {
				newLoc = loc - incDirTable[(a->_currentFacing + 2) & 7] * kTileUVSize;
				newLoc.z = tileSlopeHeight(newLoc, a);

				if (!checkBlocked(a, newLoc))
					a->move(newLoc);
				else {
					newLoc = loc - incDirTable[a->_currentFacing] * kTileUVSize;
					newLoc.z = tileSlopeHeight(newLoc, a);
					a->move(newLoc);
					unstickObject(a);
				}
			}
		}

		a->setAction(kActionStand, 0);

		remove();
	}
}

//  Go through the giving motions

} // namespace Saga2
