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

bool MotionTask::freeFall(TilePoint &newPos, StandingTileInfo &sti) {
	int16 tHeight;
	TilePoint tPos;
	uint8 objCrossSection;

	tHeight = tileSlopeHeight(newPos, _object, &sti);

	if (_object->_data.objectFlags & kObjectFloating)
		return false;

	_velocity.u = (newPos.u - _object->_data.location.u) * 2 / 3;
	_velocity.v = (newPos.v - _object->_data.location.v) * 2 / 3;
	_velocity.z = (newPos.z - _object->_data.location.z) * 2 / 3;
	//	_velocity.z = 0;

	//  If terrain is HIGHER (or even sligtly lower) than we are
	//  currently at, then try climbing it.

	if (tHeight >= newPos.z - kGravity * 4) {
	supported:
		if (_motionType != kMotionTypeWalk || tHeight <= newPos.z || !(_flags & kMfInWater)) {
			if (tHeight > newPos.z + kMaxStepHeight) {
				unstickObject(_object);
				tHeight = tileSlopeHeight(newPos, _object, &sti);
			}
			newPos.z = tHeight;
			//			setObjectSurface( _object, sti );
			return false;
		} else {
			_motionType = kMotionTypeRise;
			_immediateLocation.z = tHeight;
			_object->move(newPos);
			return true;
		}
	}

	//  Otherwise, begin a fall sequence...
	tPos = newPos;

	//  Attempt to solve cases where he gets stuck in falling,
	//  by checking the contact of what he's about to fall on.
	if (tPos.z > tHeight)
		tPos.z--;
	//  See if we fell on something.
	if (checkContact(_object, tPos) == kBlockageNone) {
	falling:
		if (_motionType != kMotionTypeWalk || newPos.z > kGravity * 4 || tHeight >= 0) {
			_motionType = kMotionTypeThrown;

			//			newPos = tPos;
			_object->move(tPos);
			return true;
		} else {
			newPos = tPos;
			return false;
		}
	}

	//  If we fall on something, reduce velocity due to impact.
	//  Try a couple of probes to see if we can fall in
	//  other directions.
	objCrossSection = _object->proto()->crossSection;

	tPos.u += objCrossSection;
	if (!checkBlocked(_object, tPos) && !checkContact(_object, tPos))
		goto falling;

	tPos.u -= objCrossSection * 2;
	if (!checkBlocked(_object, tPos) && !checkContact(_object, tPos))
		goto falling;

	tPos.u += objCrossSection;
	tPos.v += objCrossSection;
	if (!checkBlocked(_object, tPos) && !checkContact(_object, tPos))
		goto falling;

	tPos.v -= objCrossSection * 2;
	if (!checkBlocked(_object, tPos) && !checkContact(_object, tPos))
		goto falling;

	//  There is no support for the object and there is no place to fall
	//  so cheat and pretend this whole mess never happened.
	tPos = newPos;

	tPos.u += objCrossSection;
	tHeight = tileSlopeHeight(tPos, _object, &sti);
	if (tHeight <= tPos.z + kMaxStepHeight && tHeight >= tPos.z - kGravity * 4) {
		newPos = tPos;
		goto supported;
	}

	tPos.u -= objCrossSection * 2;
	tHeight = tileSlopeHeight(tPos, _object, &sti);
	if (tHeight <= tPos.z + kMaxStepHeight && tHeight >= tPos.z - kGravity * 4) {
		newPos = tPos;
		goto supported;
	}

	tPos.u += objCrossSection;
	tPos.v += objCrossSection;
	tHeight = tileSlopeHeight(tPos, _object, &sti);
	if (tHeight <= tPos.z + kMaxStepHeight && tHeight >= tPos.z - kGravity * 4) {
		newPos = tPos;
		goto supported;
	}

	tPos.v -= objCrossSection * 2;
	tHeight = tileSlopeHeight(tPos, _object, &sti);
	if (tHeight <= tPos.z + kMaxStepHeight && tHeight >= tPos.z - kGravity * 4) {
		newPos = tPos;
		goto supported;
	}

	//  If we STILL cannot find support for the object, change its
	//  position and try again.  This should be very rare.
	newPos.z--;
	_object->move(newPos);
	unstickObject(_object);
	newPos = _object->getLocation();
	return true;
}

//-----------------------------------------------------------------------
//	Calls the handling routine for each active motion task

} // namespace Saga2
