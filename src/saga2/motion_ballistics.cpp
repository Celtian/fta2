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

void MotionTask::ballisticAction() {
	TilePoint totalVelocity, // total velocity vector
	    stepVelocity,        // sub-velocity vector
	    location, newPos;

	int16 minDim, vectorSteps;

	GameObject *obj = _object;
	ProtoObj *proto = obj->proto();

	if (isActor(obj)) {
		//  Before anything else make sure the actor is in an
		//  uninterruptable
		((Actor *)obj)->setInterruptablity(false);
	}

	//  Add the force of gravity to the acceleration.

	if (!(_flags & kMfInWater)) {
		_velocity.z -= kGravity;
	} else {
		_velocity.u = _velocity.v = 0;
		_velocity.z = -kGravity;
	}
	location = obj->getLocation();

	//	WriteStatusF( 6, "%d %d %d", _data.location.u, _data.location.v, _data.location.z );

	//  Because we live in a point-sampled universe, we need to make
	//  sure that objects which are moving extremely fast don't
	//  undersample the terrain. We do this by breaking the velocity
	//  vector into smaller vectors, and handling them individually.

	totalVelocity = _velocity;

	//  Make Up For Rounding Errors In ThrowTo

	if (_uFrac) {
		_uErrorTerm += ABS(_uFrac);

		if (_uErrorTerm >= _steps) {
			_uErrorTerm -= _steps;
			if (_uFrac > 0)
				totalVelocity.u++;
			else
				totalVelocity.u--;
		}
	}

	if (_vFrac) {
		_vErrorTerm += ABS(_vFrac);

		if (_vErrorTerm >= _steps) {
			_vErrorTerm -= _steps;
			if (_vFrac > 0)
				totalVelocity.v++;
			else
				totalVelocity.v--;
		}
	}

	//  Determine which dimension is smaller, width or height.
	minDim = MAX<int16>(MIN<int16>(proto->height, proto->crossSection * 2), 1);

	//  "vectorSteps" is the number of increments we are going to process
	//  this vector.

	vectorSteps = ((totalVelocity.magnitude() - 1) / minDim) + 1;

	if (isActor(obj) && _velocity.magnitude() > 16) {
		Actor *a = (Actor *)obj;

		if (a->isActionAvailable(kActionFreeFall))
			a->setAction(kActionFreeFall, 0);
	}

	for (int i = 0; i < vectorSteps; i++) {
		int16 stepsLeft = vectorSteps - i;
		GameObject *collisionObject;

		//  REM: This would be better as a rounded division...

		//  Compute the small velocity vector for this increment,
		//  and then subtract it from the total _velocity.

		stepVelocity = totalVelocity / stepsLeft;
		totalVelocity -= stepVelocity;

		//  Compute the new position of the object

		newPos = location + stepVelocity;

		//  See if the object ran into anything. If it didn't, then
		//  update the coord and try again.

		if (isActor(obj)) {
			Actor *a = (Actor *)obj;

			if (a == getCenterActor() && checkLadder(a, newPos))
				return;
		}

		if (checkContact(obj, newPos, &collisionObject) == false) {
			location = newPos;
		} else {
			TilePoint oldVelocity = _velocity;

			if (_motionType == kMotionTypeShot && collisionObject != nullptr) {
				//  If this motion is for a shot arrow and we did not
				//  collide with our target object just continue the
				//  motion as if there was no collision.
				if (collisionObject == _targetObj) {
					if (_object->strike(_o.enactor->thisID(), _targetObj->thisID())) {
						//  The arrow struck, so delete the arrow and
						//  end this motion
						remove();
						_object->deleteObject();
						return;
					} else {
						//  If the arrow failed to strike continue the
						//  arrows flight as if there was no collision.
						_targetObj = nullptr;
						location = newPos;
						continue;
					}
				} else {
					location = newPos;
					continue;
				}
			}

			if (unstickObject(obj))
				return;

			//  "probe" is a bitfield which will indicate which
			//  directions the obstructions lie in.

			int16 probe = 0;

			//  Probe along each of the three coordinate axes

			if (checkBlocked(obj,
			                 TilePoint(newPos.u, obj->_data.location.v, obj->_data.location.z))) {
				probe |= (1 << 0);
			}

			if (checkBlocked(obj,
			                 TilePoint(obj->_data.location.u, newPos.v, obj->_data.location.z))) {
				probe |= (1 << 1);
			}

			if (checkContact(obj,
			                 TilePoint(obj->_data.location.u, obj->_data.location.v, newPos.z))) {
				probe |= (1 << 2);
			}

			//  If there are no obstructions along the orthogonal
			//  directions, then we must have hit a corner. In this
			//  case, we just bounce directly backwards.

			if (probe == 0) {
				_velocity = -_velocity / 2;
				totalVelocity = -totalVelocity / 2;
			} else {
				if (probe & (1 << 0)) { // If struck wall in U direction
					_velocity.u = -_velocity.u / 2;
					totalVelocity.u = -totalVelocity.u / 2;
				} else {
					_velocity.u = (_velocity.u * 2) / 3;
					totalVelocity.u = (totalVelocity.u * 2) / 3;
				}

				if (probe & (1 << 1)) { // If struck wall in V direction
					_velocity.v = -_velocity.v / 2;
					totalVelocity.v = -totalVelocity.v / 2;
				} else {
					_velocity.v = (_velocity.v * 2) / 3;
					totalVelocity.v = (totalVelocity.v * 2) / 3;
				}

				if (probe & (1 << 2)) { // If struct wall in Z direction
					_velocity.z = -_velocity.z / 2;
					totalVelocity.z = -totalVelocity.z / 2;
				} else {
					_velocity.z = (_velocity.z * 2) / 3;
					totalVelocity.z = (totalVelocity.z * 2) / 3;
				}
			}
			_uFrac = _vFrac = 0;
			if (_motionType == kMotionTypeShot && obj->isMissile())
				obj->_data.missileFacing = missileDir(_velocity);

			//  If the ballistic object is an actor hitting the
			//  ground, then instead of bouncing, we'll just have
			//  them absorb the impact

			if (isActor(obj) && probe & (1 << 2)) {
				StandingTileInfo sti;

				if (freeFall(location, sti) == false) {
					int16 velocityMagnitude = oldVelocity.magnitude();

					fallingDamage(obj, velocityMagnitude);
					obj->move(location);
					if (!((Actor *)obj)->isDead()) {
						_motionType =
						    velocityMagnitude <= 16 ? kMotionTypeLand : kMotionTypeLandBadly;
						_flags |= kMfReset;
						setObjectSurface(obj, sti);
					} else {
						setObjectSurface(obj, sti);
						remove();
					}
					return;
				} else {
					setObjectSurface(obj, sti);
					//  If the object is falling, then
					//  freeFall will have already modified the
					//  object's _data.location
					return;
				}
			} else if (_velocity.u < 2 && _velocity.u > -2 && _velocity.v < 2 && _velocity.v > -2 &&
			           _velocity.z < 2 && _velocity.z > -2) {
				StandingTileInfo sti;

				//  If the reduced velocity after impact is
				//  very small, then we'll assume that the object
				//  has come to rest.

				if (freeFall(location, sti) == false) {
					obj->move(location);
					remove(); // delete motion task
					setObjectSurface(obj, sti);
					return;
				}
				setObjectSurface(obj, sti);
				return;
			}
			//  Otherwise, since we struck a wall at high velocity,
			//  we just drop this small velocity vector from our
			//  calculations, and continue with the next iteration
			//  of the loop.
		}
	}

	obj->move(location);
}

//-----------------------------------------------------------------------
//	Get the coordinates of the next waypoint.

} // namespace Saga2
