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
#include "saga2/motion_walk_internal.h"

namespace Saga2 {
#define VISUAL1 0
bool unstickObject(GameObject *obj);
int32 currentGamePerformance();
extern bool interruptableMotionsPaused;
extern uint16 uMaxMasks[4], uMinMasks[4], vMaxMasks[4], vMinMasks[4];
extern SpellStuff *spellBook;

void MotionTask::findWalkTarget(WalkState &state) {
	for (;;) {
		//  The "reset" flag indicates that the final target has
		//  changed since the last time this routine was called.
		if (!(_flags & kMfReset)) {
			//  Compute the vector and distance of the current
			//  position to the next "immediate" target.
			state.targetVector = state.immediateTarget - _object->_data.location;
			state.targetDist = state.targetVector.quickHDistance();

			//  If we're not already there, then proceed towards
			//  the target.
			if (state.targetDist > 0 || ABS(state.targetVector.z) > kMaxStepHeight)
				break;
		}

		if (nextWayPoint() == false) {
			//  If no waypoint could be found and this motion task has
			//  a path find request, then go into "wait" mode.
			if (_pathFindTask)
				state.moveTaskWaiting = true;
			else
				state.moveTaskDone = true;
			break;
		} else {
			_flags &= ~kMfReset;
			state.immediateTarget = getImmediateTarget();
		}
	}
}

void MotionTask::chooseWalkStep(WalkState &state) {
	Actor *a = (Actor *)_object;
	state.moveBlocked = false;

	if (state.moveTaskDone || state.moveTaskWaiting) {
		state.movementDirection = a->_currentFacing;
	} else if (state.targetDist == 0 && ABS(state.targetVector.z) > kMaxStepHeight) {
		if (_pathFindTask) {
			state.movementDirection = a->_currentFacing;
			state.moveTaskWaiting = true;
		} else {
			state.movementDirection = a->_currentFacing;
			state.moveBlocked = true;
		}
	} else if (state.targetDist <= state.speed) {
		int16 blockageType;

		//  If we're near the target, then don't bother with
		//  a smooth movement, just jump right there.
		state.movementDirection = state.targetVector.quickDir();
		//		movementDirection = a->currentFacing;

		//  Set the new _data.location to the character's _data.location.
		state.newPos.u = state.immediateTarget.u;
		state.newPos.v = state.immediateTarget.v;
		state.newPos.z = _object->_data.location.z;

		//  Determine the direction the character must spin
		//  to be at the correct movement angle.
		state.directionAngle = (((state.movementDirection - a->_currentFacing) + 4) & 7) - 4;

		//  Test terrain. Note that if the character is spinning more than 1
		//  octant this frame, then they cannot move so a terrain test is unneeded.
		if (state.directionAngle <= 1 && state.directionAngle >= -1) {
			//  Test the terrain to see if we can go there.
			if ((blockageType = checkWalkable(_object, state.newPos)) != false) {
				//  Try stepping up to a higher terrain too.
				state.newPos.z = _object->_data.location.z + kMaxStepHeight;
				if (checkWalkable(_object, state.newPos) != kBlockageNone) {
					//  If there is a path find task pending, put the walk action
					//  on hold until it finishes, else, abort the walk action.
					if (_pathFindTask)
						state.moveTaskWaiting = true;
					else {
						state.movementDirection = a->_currentFacing;
						state.moveBlocked = true;
					}
					/*                  if (!(_flags & kMfPathFind) || nextWayPoint() == false)
										{
											state.moveBlocked = true;
											_flags |= blocked;
											state.newPos.z = _object->_data.location.z;

										}*/
				}
			}
		}
	} else {
		int16 height;
		bool foundPath = false;

		state.movementDirection = state.targetVector.quickDir();

		//  Calculate new object position along direction vector.
		TilePoint pos =
			_object->_data.location + state.targetVector * state.speed / state.targetDist;

#if DEBUG * 0
		TPLine(_object->_data.location, pos);
#endif

		//  Check the terrain in various directions.
		//  Check in the forward direction first, at various heights

		for (height = 0; height <= kMaxStepHeight; height += kMaxSmoothStep) {
			//  This code has him move along the exact direction
			//  vector, even if it's not aligned with one of the
			//  cardinal directions.

			pos.z = _object->_data.location.z + height;

			if (!checkWalkable(_object, pos)) {
				state.newPos = pos;
				foundPath = true;
				break;
			}
		}

		//  Check left and right facings if a path was not found in
		//  the forward direction.

		if (foundPath == false) {
			int16 leftDir = spinLeft(state.movementDirection),
				  rightDir = spinRight(state.movementDirection);

			for (height = 0; height <= kMaxStepHeight; height += 8) {
				if (checkWalk(rightDir, state.speedScale, height, state.newPos)) {
					state.movementDirection = rightDir;
					foundPath = true;
					break;
				}

				if (checkWalk(leftDir, state.speedScale, height, state.newPos)) {
					state.movementDirection = leftDir;
					foundPath = true;
					break;
				}
			}
		}

		//  Let's try moving at a right angle to the current path to
		//  get around this annoying obstacle...

		if (foundPath == false) {
			if (state.targetVector.u > state.speed / 2 &&
				checkWalk(kDirUpRight, state.speedScale, 0, state.newPos)) {
				state.movementDirection = kDirUpRight;
				foundPath = true;
			} else if (-state.targetVector.u > state.speed / 2 &&
					   checkWalk(kDirDownLeft, state.speedScale, 0, state.newPos)) {
				state.movementDirection = kDirDownLeft;
				foundPath = true;
			} else if (state.targetVector.v > state.speed / 2 &&
					   checkWalk(kDirUpLeft, state.speedScale, 0, state.newPos)) {
				state.movementDirection = kDirUpLeft;
				foundPath = true;
			} else if (-state.targetVector.v > state.speed / 2 &&
					   checkWalk(kDirDownRight, state.speedScale, 0, state.newPos)) {
				state.movementDirection = kDirDownRight;
				foundPath = true;
			}
		}

		//  If we just couldn't find a valid path no matter how hard
		//  we tried, then just give up and say that we were blocked.

		if (foundPath == false) {

			//  If there is a path find task pending, put the walk action
			//  on hold until it finishes, else, abort the walk action.
			if (_pathFindTask)
				state.moveTaskWaiting = true;
			else {
				state.movementDirection = a->_currentFacing;
				state.moveBlocked = true;
			}
		}
	}
}

} // namespace Saga2
