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

bool MotionTask::nextWayPoint() {
	//  If the pathfinder hasn't managed to determine waypoints
	//  yet, then return failure.
	//	if ( ( _flags & kMfPathFind ) && _pathCount < 0 ) return false;

	//  If there are still waypoints in the path list, then
	//  retrieve the next waypoint.
	if ((_flags & (kMfPathFind | kMfWandering)) && _pathIndex < _pathCount) {
		TilePoint wayPointVector(0, 0, 0);

		if (_pathIndex > 0)
			wayPointVector = _immediateLocation - _object->_data.location;

		if (wayPointVector.quickHDistance() == 0)
			//  Next vertex in path polyline
			_immediateLocation = _pathList[_pathIndex++];
		else
			return false;
	} else {
		if (_flags & kMfWandering) {
			_immediateLocation = Nowhere;
			if (_pathFindTask == nullptr)
				RequestWanderPath(this, getPathFindIQ(_object));
		} else if (_flags & kMfAgitated) {
			_immediateLocation = Nowhere;
		} else {
			//  If we've gone off the end of the path list,
			//  and we're not at the target yet, request more waypoints then
			//  use dumb pathfinding until the pathfinder finishes it's task.

			if ((_finalTarget - _object->_data.location).quickHDistance() > 0 ||
			    ABS(_finalTarget.z - _object->_data.location.z) > kMaxStepHeight) {
				//  If no pathfind in progress
				if ((_flags & kMfPathFind) && !(_flags & kMfFinalPath) && _pathFindTask == nullptr)
					RequestPath(this, getPathFindIQ(_object));

				//  Set the immediate target to the final target,
				_immediateLocation = _finalTarget;
			}
			//  else we're close enough to call it quits.
			else
				return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------
//	Test to see if actor can walk in a given direction

bool MotionTask::checkWalk(int16 dir, int16 speed, int16 stepUp, TilePoint &pos) {
	TilePoint newPos;

	//  Check the terrain in various directions.
	//  Check in the forward direction first, at various heights

	newPos = _object->_data.location + (dirTable[dir] * speed) / 2;
	newPos.z = _object->_data.location.z + stepUp;

	if (checkWalkable(_object, newPos))
		return false;

	//	movementDirection = direction;
	pos = newPos;
	return true;
}

//-----------------------------------------------------------------------
//	Handle actions for characters walking and running

struct MotionTask::WalkState {
	enum WalkType { kWalkNormal, kWalkSlow, kWalkRun, kWalkStairs };
	TilePoint immediateTarget, newPos, targetVector;
	int16 targetDist = 0;
	int16 movementDirection, directionAngle;
	int16 moveBlocked, speed = kWalkSpeed, speedScale = 2;
	StandingTileInfo sti;
	bool moveTaskWaiting = false, moveTaskDone = false;
	WalkType walkType = kWalkNormal;
};

bool MotionTask::prepareWalk(WalkState &state) {
	Actor *a = (Actor *)_object;
	ActorAppearance *aa = a->_appearance;
	//  Set the speed of movement based on whether we are walking
	//  or running. Running only occurs after we have accelerated.
	if (_flags & kMfRequestRun && _runCount == 0 && !(_flags & (kMfInWater | kMfOnStairs))) {
		state.speed = kRunSpeed;
		state.speedScale = 4;
		state.walkType = WalkState::kWalkRun;

		//  If we can see this actor, and the actor's run frames
		//  have not been loaded, then downgrade this action to
		//  a walk (but request the run frames).
		if (aa && !aa->isBankLoaded(kSprRunBankNum)) {
			state.walkType = WalkState::kWalkNormal;
			aa->requestBank(kSprRunBankNum);
		}
	}

	//  If for some reason we cannot run at this time, then
	//  set up for a walk instead.
	if (state.walkType != WalkState::kWalkRun) {
		if (!(_flags & kMfOnStairs)) {
			if (!(_flags & kMfInWater)) {
				state.speed = kWalkSpeed;
				state.speedScale = 2;
				state.walkType = WalkState::kWalkNormal;
			} else {
				state.speed = kSlowWalkSpeed;
				state.speedScale = 1;
				state.walkType = WalkState::kWalkSlow;

				//  reset run count if actor walking slowly
				_runCount = MAX<int16>(_runCount, 8);
			}

			//  If we can see this actor, and this actor's walk
			//  frames have not been loaded, then downgrade this
			//  action to a stand (i.e. do nothing).
			if (aa && !aa->isBankLoaded(kSprWalkBankNum)) {
				aa->requestBank(kSprWalkBankNum);
				return false;
			}
		} else {
			state.speed = kSlowWalkSpeed;
			state.speedScale = 1;
			state.walkType = WalkState::kWalkStairs;

			//  reset run count if actor walking on stairs
			_runCount = MAX<int16>(_runCount, 8);
		}
	}

	return true;
}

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

int16 MotionTask::walkAnimation(WalkState &state) {
	Actor *a = (Actor *)_object;
	int16 newAction;
	if (state.sti.surfaceTile != nullptr &&
		(state.sti.surfaceTile->combinedTerrainMask() & kTerrainStair) &&
		a->isActionAvailable(kActionSpecial7)) {
		Direction stairsDir;
		uint8 *cornerHeight;

		cornerHeight = state.sti.surfaceTile->attrs.cornerHeight;

		if (cornerHeight[0] == 0 && cornerHeight[1] == 0)
			stairsDir = 1;
		else if (cornerHeight[1] == 0 && cornerHeight[2] == 0)
			stairsDir = 3;
		else if (cornerHeight[2] == 0 && cornerHeight[3] == 0)
			stairsDir = 5;
		else
			stairsDir = 7;

		if (a->_currentFacing == stairsDir) {
			//  walk up stairs
			newAction = kActionSpecial7;
			_flags |= kMfOnStairs;
		} else if (a->_currentFacing == ((stairsDir - 4) & 0x7)) {
			//  walk down stairs
			newAction = kActionSpecial8;
			_flags |= kMfOnStairs;
		} else {
			_flags &= ~kMfOnStairs;
			if (state.walkType == WalkState::kWalkStairs)
				state.walkType = WalkState::kWalkNormal;
			newAction = (state.walkType == WalkState::kWalkRun) ? kActionRun : kActionWalk;
		}
	} else {
		_flags &= ~kMfOnStairs;
		if (state.walkType == WalkState::kWalkStairs)
			state.walkType = WalkState::kWalkNormal;
		newAction = (state.walkType == WalkState::kWalkRun) ? kActionRun : kActionWalk;
	}
	return newAction;
}

void MotionTask::continueWalkAnimation(WalkState &state) {
	Actor *a = (Actor *)_object;
	if (state.walkType != WalkState::kWalkSlow)
		a->nextAnimationFrame();
	else {
		if (_flags & kMfNextAnim)
			a->nextAnimationFrame();
		_flags ^= kMfNextAnim;
	}
}

void MotionTask::advanceWalkAnimation(WalkState &state, int16 newAction) {
	Actor *a = (Actor *)_object;
	if (a->_currentAnimation == newAction) {
		//  If we are already doing that action, then
		//  just continue doing it.
		continueWalkAnimation(state);
	} else if (a->_currentAnimation == kActionWalk || a->_currentAnimation == kActionRun ||
			   a->_currentAnimation == kActionSpecial7 || a->_currentAnimation == kActionSpecial8) {
		//  If we are running instead of walking or
		//  vice versa, then change to the new action
		//  but don't break stride
		a->setAction(newAction, kAnimateRepeat | kAnimateNoRestart);

		continueWalkAnimation(state);
	} else {
		// If we weren't walking or running before, then start
		// walking/running and reset the sequence.
		a->setAction(newAction, kAnimateRepeat);
		if (state.walkType == WalkState::kWalkSlow)
			_flags |= kMfNextAnim;
	}
}

void MotionTask::finishWalkStep(WalkState &state) {
	Actor *a = (Actor *)_object;
	if (state.movementDirection != a->_currentFacing) {
		//  Determine the direction the character must spin
		//  to be at the correct movement angle.
		state.directionAngle = (((state.movementDirection - a->_currentFacing) + 4) & 7) - 4;

		//  If the direction is at a right angle or behind
		//  the character, then they cannot move.

		if (state.directionAngle < 0) {
			a->_currentFacing = spinRight(a->_currentFacing);
		} else {
			a->_currentFacing = spinLeft(a->_currentFacing);
		}
	}

	if (state.moveTaskDone) {
		remove(kMotionCompleted);
	} else if (state.moveBlocked) {
		a->setAction(kActionStand, 0);
		if (_flags & kMfAgitatable) {
			if (freeFall(_object->_data.location, state.sti))
				return;

			//  When he starts running again, then have him walk only.
			_runCount = MAX<int16>(_runCount, 8);

			//  We're blocked so we're going to wander in a random
			//  direction for a random duration
			_flags |= kMfAgitated | kMfReset;

			_direction = g_vm->_rnd->getRandomNumber(7);
			actionCounter = 8 + g_vm->_rnd->getRandomNumber(7);

			//  Discard the path
			if (_flags & kMfPathFind) {
				_flags &= ~kMfFinalPath;
				_pathIndex = _pathCount = 0;
			}
		} else
			remove(kMotionWalkBlocked);
	} else if (state.moveTaskWaiting || state.movementDirection != a->_currentFacing) {
		//  When he starts running again, then have him walk only.
		_runCount = MAX<int16>(_runCount, 8);

		a->setAction(kActionStand, 0);
		freeFall(_object->_data.location, state.sti);
	} else {
		if (a == getCenterActor() && checkLadder(a, state.newPos))
			return;

		int16 tHeight;

		_flags &= ~kMfBlocked;

		tHeight = tileSlopeHeight(state.newPos, _object, &state.sti);

		//  This is a kludge to keep the character from
		//  "jumping" as he climbs up a small step.

		if (tHeight >= _object->_data.location.z -
		                   kMaxSmoothStep *
		                       ((state.sti.surfaceTile != nullptr &&
		                         (state.sti.surfaceTile->combinedTerrainMask() & kTerrainStair))
		                            ? 4
		                            : 1) &&
		    tHeight < state.newPos.z)
			state.newPos.z = tHeight;

		if (freeFall(state.newPos, state.sti) == false) {
			int16 newAction;

			newAction = walkAnimation(state);

			_object->move(state.newPos);

			//  Determine if the new action is running
			//  or walking.

			advanceWalkAnimation(state, newAction);

			if (_runCount > 0)
				_runCount--;
			setObjectSurface(_object, state.sti);
		}
	}
}

void MotionTask::walkAction() {
	assert(isActor(_object));
	Actor *a = (Actor *)_object;
	WalkState state;
	state.immediateTarget = getImmediateTarget();
	if (a->isImmobile()) {
		remove(kMotionWalkBlocked);
		return;
	}
	a->setInterruptablity(true);
	if (!prepareWalk(state))
		return;
	if ((_flags & kMfAgitated) && --actionCounter <= 0) {
		_flags &= ~kMfAgitated;
		_flags |= kMfPathFind | kMfReset;
	}

	findWalkTarget(state);

#if VISUAL1
	extern void ShowObjectSection(GameObject * obj);
	extern void TPLine(const TilePoint &start, const TilePoint &stop);
	{
		TilePoint curPt, wayPt, pt1, pt2;

		//		TPLine( a->getLocation(), _immediateLocation );
		curPt = a->getLocation();
		wayPt = state.immediateTarget;

		for (int i = _pathIndex - 1; i < _pathCount;) {
			TPLine(curPt, wayPt);
			pt1 = pt2 = wayPt;
			pt1.u -= 2;
			pt1.v -= 2;
			pt2.u -= 2;
			pt2.v += 2;
			TPLine(pt1, pt2);
			pt1.u += 4;
			pt1.v += 4;
			TPLine(pt1, pt2);
			pt2.u += 4;
			pt2.v -= 4;
			TPLine(pt1, pt2);
			pt1.u -= 4;
			pt1.v -= 4;
			TPLine(pt1, pt2);

			curPt = wayPt;
			wayPt = _pathList[++i];
		}

		ShowObjectSection(a);
	}
#endif

	chooseWalkStep(state);
	finishWalkStep(state);
}

//-----------------------------------------------------------------------
//	Climb up a ladder

} // namespace Saga2
