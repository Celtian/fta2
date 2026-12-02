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

struct CombatMotionSet {
	const uint8 *list; //  Array of motion types
	uint16 listSize;   //  Size of array

	//  Select randome element from the array
	uint8 selectRandom() const { return list[g_vm->_rnd->getRandomNumber(listSize - 1)]; }
};

//  Offensive combat actions

//  Construct a set of all two handed swing types
const uint8 twoHandedSwingArray[] = {
    MotionTask::kTwoHandedSwingHigh,      MotionTask::kTwoHandedSwingLow,
    MotionTask::kTwoHandedSwingLeftHigh,  MotionTask::kTwoHandedSwingLeftLow,
    MotionTask::kTwoHandedSwingRightHigh, MotionTask::kTwoHandedSwingRightLow,
};

const CombatMotionSet twoHandedSwingSet = {twoHandedSwingArray, ARRAYSIZE(twoHandedSwingArray)};

//  Construct a subset of all high two handed swing types
const uint8 twoHandedHighSwingArray[] = {
    MotionTask::kTwoHandedSwingHigh,
    MotionTask::kTwoHandedSwingLeftHigh,
    MotionTask::kTwoHandedSwingRightHigh,
};

const CombatMotionSet twoHandedHighSwingSet = {twoHandedHighSwingArray,
                                               ARRAYSIZE(twoHandedHighSwingArray)};

//  Construct a subset of all low two handed swing types
const uint8 twoHandedLowSwingArray[] = {
    MotionTask::kTwoHandedSwingLow,
    MotionTask::kTwoHandedSwingLeftLow,
    MotionTask::kTwoHandedSwingRightLow,
};

const CombatMotionSet twoHandedLowSwingSet = {twoHandedLowSwingArray,
                                              ARRAYSIZE(twoHandedLowSwingArray)};

//-----------------------------------------------------------------------
//  Handle all two handed swing motions

void MotionTask::twoHandedSwingAction() {
	//  If the reset flag is set, initialize the motion
	if (_flags & kMfReset) {
		//  Let the game engine know about this aggressive act
		logAggressiveAct(_object->thisID(), _targetObj->thisID());

		//  Notify the target actor that he is being attacked
		if (isActor(_targetObj))
			((Actor *)_targetObj)->evaluateMeleeAttack((Actor *)_object);

		//  Create an animation type lookup table
		static const uint8 animationTypeArray[] = {
		    kActionTwoHandSwingHigh,    kActionTwoHandSwingLow,       kActionTwoHandSwingLeftHigh,
		    kActionTwoHandSwingLeftLow, kActionTwoHandSwingRightHigh, kActionTwoHandSwingRightLow,
		};

		Actor *a = (Actor *)_object;
		uint8 actorAnimation;
		int16 actorMidAltitude, targetAltitude = _targetObj->getLocation().z;

		const CombatMotionSet *availableSet;

		//  Calculate the altitude of the actor's mid section
		actorMidAltitude = a->getLocation().z + (a->proto()->height >> 1);

		if (targetAltitude > actorMidAltitude)
			//  The target is higher than the actor's midsection
			availableSet = &twoHandedHighSwingSet;
		else {
			uint8 targetHeight = _targetObj->proto()->height;

			if (targetAltitude + targetHeight < actorMidAltitude)
				//  The target is below the actor's midsection
				availableSet = &twoHandedLowSwingSet;
			else
				//  The target is nearly the same altitude as the actor
				availableSet = &twoHandedSwingSet;
		}

		//  Calculate the direction of the attack
		_direction = (_targetObj->getLocation() - a->getLocation()).quickDir();

		//  Randomly select a combat motion type from the available set
		_combatMotionType = availableSet->selectRandom();
		actorAnimation = animationTypeArray[_combatMotionType];

		if (a->_appearance != nullptr && a->isActionAvailable(actorAnimation)) {
			//  Compute the number of frames in the animation before the
			//  actual strike
			actionCounter = a->animationFrames(actorAnimation, _direction) - 2;

			a->setAction(actorAnimation, 0);

			//  Set this flag to indicate that the animation is actually
			//  being played
			_flags |= kMfNextAnim;
		} else {
			actionCounter = 2;

			//  Clear this flag to indicate that the animation is not
			//  being played
			_flags &= ~kMfNextAnim;
		}

		a->setActionPoints(computeTurnFrames(a->_currentFacing, _direction) + 10);

		_flags &= ~kMfReset;
	} else
		//  Call the generic offensive melee function
		offensiveMeleeAction();
}

//  Construct a set of all one handed swing types
const uint8 oneHandedSwingArray[] = {
    MotionTask::kOneHandedSwingHigh,
    MotionTask::kOneHandedSwingLow,
    //				MotionTask::kOneHandedThrust,
};

const CombatMotionSet oneHandedSwingSet = {oneHandedSwingArray, ARRAYSIZE(oneHandedSwingArray)};

//  Construct a subset of all high one handed swing types
const uint8 oneHandedHighSwingArray[] = {
    MotionTask::kOneHandedSwingHigh,
};

const CombatMotionSet oneHandedHighSwingSet = {oneHandedHighSwingArray,
                                               ARRAYSIZE(oneHandedHighSwingArray)};

//  Construct a subset of all low one handed swing types
const uint8 oneHandedLowSwingArray[] = {
    MotionTask::kOneHandedSwingLow,
};

const CombatMotionSet oneHandedLowSwingSet = {oneHandedLowSwingArray,
                                              ARRAYSIZE(oneHandedLowSwingArray)};

//-----------------------------------------------------------------------
//  Handle all one handed swing motions

void MotionTask::oneHandedSwingAction() {
	if (_flags & kMfReset) {
		//  Let the game engine know about this aggressive act
		logAggressiveAct(_object->thisID(), _targetObj->thisID());

		//  Notify the target actor that he is being attacked
		if (isActor(_targetObj))
			((Actor *)_targetObj)->evaluateMeleeAttack((Actor *)_object);

		//  Create an animation type lookup table
		static const uint8 animationTypeArray[] = {
		    kActionSwingHigh,
		    kActionSwingLow,
		};

		Actor *const a = (Actor *)_object;
		uint8 actorAnimation;
		int16 actorMidAltitude, targetAltitude = _targetObj->getLocation().z;

		const CombatMotionSet *availableSet;

		//  Calculate the altitude of the actor's mid section
		actorMidAltitude = a->getLocation().z + (a->proto()->height >> 1);

		if (targetAltitude > actorMidAltitude)
			//  The target is higher than the actor's midsection
			availableSet = &oneHandedHighSwingSet;
		else {
			uint8 targetHeight = _targetObj->proto()->height;

			if (targetAltitude + targetHeight < actorMidAltitude)
				//  The target is below the actor's midsection
				availableSet = &oneHandedLowSwingSet;
			else
				//  The target is nearly the same altitude as the actor
				availableSet = &oneHandedSwingSet;
		}

		//  Calculate the direction of the attack
		_direction = (_targetObj->getLocation() - a->getLocation()).quickDir();

		//  Randomly select a combat motion type from the available set
		_combatMotionType = availableSet->selectRandom();

		/*      if ( _combatMotionType == kOneHandedThrust )
		        {
		            //  Initialize the thrust motion
		        }
		        else*/
		{
			actorAnimation = animationTypeArray[_combatMotionType];
			if (a->_appearance != nullptr && a->isActionAvailable(actorAnimation)) {
				//  Compute the number of frames in the animation before the
				//  actual strike
				actionCounter = a->animationFrames(actorAnimation, _direction) - 2;

				a->setAction(actorAnimation, 0);

				//  Set this flag to indicate that the animation is actually
				//  being played
				_flags |= kMfNextAnim;
			} else {
				actionCounter = 1;

				//  Clear this flag to indicate that the animation is not
				//  being played
				_flags &= ~kMfNextAnim;
			}
		}

		a->setActionPoints(actionCounter * 2);

		a->setActionPoints(computeTurnFrames(a->_currentFacing, _direction) + 10);

		_flags &= ~kMfReset;
	} else
		//  Call the generic offensive melee function
		offensiveMeleeAction();
}

//-----------------------------------------------------------------------
//	Compute the number of frames before the actual strike in an
//	offensive melee motion

uint16 MotionTask::framesUntilStrike() {
	//  If the melee action has not been initialized, return a safe value
	if (_flags & kMfReset)
		return maxuint16;

	uint16 turnFrames;

	turnFrames = (_direction - ((Actor *)_object)->_currentFacing) & 0x7;
	if (turnFrames > 4)
		turnFrames = 8 - turnFrames;

	return turnFrames + actionCounter;
}

//-----------------------------------------------------------------------
//	Returns a pointer to the blocking object if it applicable to
//	this motion task

GameObject *MotionTask::blockingObject(Actor *thisAttacker) {
	return isDefense() && (_d.defenseFlags & kDfBlocking) && thisAttacker == _d.attacker
	           ? _d.defensiveObj
	           : nullptr;
}

//-----------------------------------------------------------------------
//  Handle bow firing motions

void MotionTask::releaseBowProjectile() {
	Actor *a = (Actor *)_object;
	GameObject *missileWeapon;

	missileWeapon = GameObject::objectAddress(a->_leftHandObject);
	if (missileWeapon != nullptr) {
		GameObject *proj;

		//  Ask the missile weapon's prototype to get a projectile
		proj = missileWeapon->proto()->getProjectile(a->_leftHandObject, a->thisID());

		//  Shoot the projectile
		if (proj != nullptr) {
			TilePoint actorLoc = a->getLocation();
			uint8 actorCrossSection = a->proto()->crossSection,
				  projCrossSection = proj->proto()->crossSection;
			ObjectID projID;

			actorLoc.u += incDirTable[a->_currentFacing].u * (actorCrossSection + projCrossSection);
			actorLoc.v += incDirTable[a->_currentFacing].v * (actorCrossSection + projCrossSection);
			actorLoc.z += a->proto()->height * 7 / 8;

			if ((projID = proj->extractMerged(Location(actorLoc, a->IDParent()), 1)) != Nothing) {
				g_vm->_cnm->setUpdate(a->thisID());
				proj = GameObject::objectAddress(projID);
				shootObject(*proj, *a, *_targetObj, 16);
			}
		}
	}
}

void MotionTask::fireBowAction() {
	Actor *a = (Actor *)_object;

	assert(a->_leftHandObject != Nothing);

	//  Initialize the bow firing motion
	if (_flags & kMfReset) {
		//  Let the game engine know about this aggressive act
		logAggressiveAct(_object->thisID(), _targetObj->thisID());

		//  Compute the direction to the target
		_direction = (_targetObj->getLocation() - a->getLocation()).quickDir();

		if (a->_appearance != nullptr && a->isActionAvailable(kActionFireBow)) {
			//  Calculate the number of frames in the animation before the
			//  projectile is actually fired
			actionCounter = a->animationFrames(kActionFireBow, _direction) - 1;
			a->setAction(kActionFireBow, 0);

			//  Set this flag to indicate that the animation is actually
			//  being played
			_flags |= kMfNextAnim;
		} else {
			actionCounter = 1;

			//  Clear this flag to indicate that the animation is not
			//  being played
			_flags &= ~kMfNextAnim;
		}

		a->setActionPoints(computeTurnFrames(a->_currentFacing, _direction) + 10);

		if (a->_currentFacing != _direction)
			a->turn(_direction);

		_flags &= ~kMfReset;
	} else if (a->_currentFacing != _direction)
		a->turn(_direction);
	else {
		//  If the actors appearance becomes NULL, make sure this action
		//  no longer depends upon the animation
		if ((_flags & kMfNextAnim) && a->_appearance == nullptr)
			_flags &= ~kMfNextAnim;

		//  If the action counter has reached zero, get a projectile and
		//  fire it
		if (actionCounter == 0) {
			releaseBowProjectile();
		}

		if (_flags & kMfNextAnim) {
			//  Run through the animation frames
			if (!a->nextAnimationFrame()) {
				if (actionCounter >= 0)
					actionCounter--;
			} else
				remove();
		} else {
			if (actionCounter > 0)
				actionCounter--;
			else
				remove();
		}
	}
}

//-----------------------------------------------------------------------
//  Handle spell casting motions

void MotionTask::castSpellAction() {
	Actor *a = (Actor *)_object;

	//  Turn until facing the target
	if (a->_currentFacing != _direction)
		a->turn(_direction);
	else {
		if (_flags & kMfReset) {
			if (a->_appearance != nullptr && a->isActionAvailable(kActionCastSpell)) {
				//  Calculate the number of frames in the animation before the
				//  spell is case
				actionCounter = a->animationFrames(kActionCastSpell, _direction) - 1;
				a->setAction(kActionCastSpell, 0);

				//  Set this flag to indicate that the animation is actually
				//  being played
				_flags |= kMfNextAnim;
			} else {
				actionCounter = 3;

				//  Clear this flag to indicate that the animation is not
				//  being played
				_flags &= ~kMfNextAnim;
			}

			_flags &= ~kMfReset;
		}

		//  If the actors appearance becomes NULL, make sure this action
		//  no longer depends upon the animation
		if ((_flags & kMfNextAnim) && a->_appearance == nullptr)
			_flags &= ~kMfNextAnim;

		if (actionCounter == 0) {
			if (_spellObj) {
				if (_flags & kMfTAGTarg) {
					assert(_targetTAG->_data.itemType == kActiveTypeInstance);
					_spellObj->implementAction(_spellObj->getSpellID(), a->thisID(), _targetTAG);
				} else if (_flags & kMfLocTarg) {
					_spellObj->implementAction(_spellObj->getSpellID(), a->thisID(), _targetLoc);
				} else if (_targetObj) {
					_spellObj->implementAction(_spellObj->getSpellID(), a->thisID(),
					                           _targetObj->thisID());
				}
			}
		}

		if (_flags & kMfNextAnim) {
			//  Run through the animation frames
			if (!a->nextAnimationFrame()) {
				if (actionCounter >= 0)
					actionCounter--;
			} else
				remove();
		} else {
			if (actionCounter > 0)
				actionCounter--;
			else
				remove();
		}
	}
}

//-----------------------------------------------------------------------
//  Handle wand using motions

void MotionTask::useWandAction() {
	//  Initialize the wand using motion
	if (_flags & kMfReset) {
		//  Let the game engine know about this aggressive act
		logAggressiveAct(_object->thisID(), _targetObj->thisID());

		Actor *a = (Actor *)_object;

		_direction = (_targetObj->getLocation() - a->getLocation()).quickDir();

		if (a->_appearance != nullptr && a->isActionAvailable(kActionUseWand)) {
			actionCounter = a->animationFrames(kActionUseWand, _direction) - 1;
			a->setAction(kActionUseWand, 0);

			//  Set this flag to indicate that the animation is actually
			//  being played
			_flags |= kMfNextAnim;
		} else {
			actionCounter = 3;

			//  Clear this flag to indicate that the animation is not
			//  being played
			_flags &= ~kMfNextAnim;
		}

		a->setActionPoints(computeTurnFrames(a->_currentFacing, _direction) + 10);

		_flags &= ~kMfReset;
	}
	useMagicWeaponAction();
}

//  Defensive combat actions
//-----------------------------------------------------------------------
//	Handle two handed parrying motions

} // namespace Saga2
