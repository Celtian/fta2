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

void MotionTask::twoHandedParryAction() {
	if (_flags & kMfReset) {
		Actor *a = (Actor *)_object;
		int16 animationFrames;

		_direction = (_d.attacker->getLocation() - a->getLocation()).quickDir();

		if (a->_appearance != nullptr && a->isActionAvailable(kActionTwoHandParry)) {
			a->setAction(kActionTwoHandParry, 0);
			animationFrames = a->animationFrames(kActionTwoHandParry, _direction);

			//  Set this flag to indicate that the animation is actually
			//  being played
			_flags |= kMfNextAnim;
		} else {
			animationFrames = 2;

			//  Clear this flag to indicate that the animation is not
			//  being played
			_flags &= ~kMfNextAnim;
		}

		a->setActionPoints(computeTurnFrames(a->_currentFacing, _direction) + animationFrames + 1);

		_flags &= ~kMfReset;
	}
	defensiveMeleeAction();
}

//-----------------------------------------------------------------------
//	Handle one handed parrying motions

void MotionTask::oneHandedParryAction() {
	if (_flags & kMfReset) {
		Actor *a = (Actor *)_object;
		int16 animationFrames;

		_direction = (_d.attacker->getLocation() - a->getLocation()).quickDir();

		_combatMotionType = kOneHandedParryHigh;
		if (a->_appearance != nullptr && a->isActionAvailable(kActionParryHigh)) {
			a->setAction(kActionParryHigh, 0);
			animationFrames = a->animationFrames(kActionParryHigh, _direction);

			//  Set this flag to indicate that the animation is actually
			//  being played
			_flags |= kMfNextAnim;
		} else {
			animationFrames = 2;

			//  Clear this flag to indicate that the animation is not
			//  being played
			_flags &= ~kMfNextAnim;
		}

		a->setActionPoints(computeTurnFrames(a->_currentFacing, _direction) + animationFrames + 1);

		_flags &= ~kMfReset;
	}
	defensiveMeleeAction();
}

//-----------------------------------------------------------------------
//	Handle shield parrying motions

void MotionTask::shieldParryAction() {
	if (_flags & kMfReset) {
		Actor *a = (Actor *)_object;
		int16 animationFrames;

		_direction = (_d.attacker->getLocation() - a->getLocation()).quickDir();

		if (a->_appearance != nullptr && a->isActionAvailable(kActionShieldParry)) {
			a->setAction(kActionShieldParry, 0);
			animationFrames = a->animationFrames(kActionShieldParry, _direction);

			//  Set this flag to indicate that the animation is actually
			//  being played
			_flags |= kMfNextAnim;
		} else {
			animationFrames = 1;

			//  Clear this flag to indicate that the animation is not
			//  being played
			_flags &= ~kMfNextAnim;
		}

		a->setActionPoints(computeTurnFrames(a->_currentFacing, _direction) + animationFrames + 1);

		_flags &= ~kMfReset;
	}
	defensiveMeleeAction();
}

//-----------------------------------------------------------------------
//	Handle dodging motions

void MotionTask::dodgeAction() {
	Actor *a = (Actor *)_object;
	MotionTask *attackerMotion = _d.attacker->_moveTask;

	if (_flags & kMfReset) {
		//  If the attacker is not attacking, we're done
		if (attackerMotion == nullptr || !attackerMotion->isMeleeAttack()) {
			a->setInterruptablity(true);
			remove();
			return;
		}

		//  If the strike is about to land start the dodging motion
		if (attackerMotion->framesUntilStrike() <= 2) {
			int16 animationFrames;

			if (a->_appearance != nullptr &&
			    a->isActionAvailable(kActionJumpUp, a->_currentFacing)) {
				a->setAction(kActionJumpUp, 0);
				animationFrames = a->animationFrames(kActionJumpUp, a->_currentFacing);

				//  Set this flag to indicate that the animation is actually
				//  being played
				_flags |= kMfNextAnim;
			} else {
				animationFrames = 3;

				//  Clear this flag to indicate that the animation is not
				//  being played
				_flags &= ~kMfNextAnim;
			}

			actionCounter = animationFrames - 1;
			a->setActionPoints(animationFrames + 1);

			_flags &= ~kMfReset;
		}
	} else {
		//  If the actors appearance becomes NULL, make sure this action
		//  no longer depends upon the animation
		if ((_flags & kMfNextAnim) && a->_appearance == nullptr)
			_flags &= ~kMfNextAnim;

		if (_flags & kMfNextAnim) {
			//  Run through the animation frames
			if (!a->nextAnimationFrame()) {
				if (actionCounter > 0)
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
//	Handle accept hit motions

void MotionTask::acceptHitAction() {
	Actor *a = (Actor *)_object;

	if (_flags & kMfReset) {
		TilePoint newLoc = a->getLocation();
		StandingTileInfo sti;
		int16 animationFrames;

		a->_currentFacing = (_d.attacker->getWorldLocation() - a->getLocation()).quickDir();

		if (a->_appearance != nullptr && a->isActionAvailable(kActionHit, a->_currentFacing)) {
			a->setAction(kActionHit, 0);
			animationFrames = a->animationFrames(kActionHit, a->_currentFacing);

			//  Set this flag to indicate that the animation is actually
			//  being played
			_flags |= kMfNextAnim;
		} else {
			animationFrames = 1;

			//  Clear this flag to indicate that the animation is not
			//  being played
			_flags &= ~kMfNextAnim;
		}

		a->setActionPoints(animationFrames + 1);

		if (g_vm->_rnd->getRandomNumber(1)) {
			//  Calculate the new position to knock the actor back to
			newLoc += dirTable[(a->_currentFacing - 4) & 0x7];

			//  If the actor is not blocked, move him back
			if (!checkBlocked(a, newLoc)) {
				newLoc.z = tileSlopeHeight(newLoc, a, &sti);
				a->move(newLoc);
				setObjectSurface(a, sti);
			}
		}

		_flags &= ~kMfReset;
	} else {
		//  If the actors appearance becomes NULL, make sure this action
		//  no longer depends upon the animation
		if ((_flags & kMfNextAnim) && a->_appearance == nullptr)
			_flags &= ~kMfNextAnim;

		if (_flags & kMfNextAnim) {
			if (a->nextAnimationFrame())
				remove();
		} else
			remove();
	}
}

//-----------------------------------------------------------------------
//	Handle fall down motions

void MotionTask::fallDownAction() {
	Actor *a = (Actor *)_object;

	if (_flags & kMfReset) {
		TilePoint newLoc = a->getLocation();
		StandingTileInfo sti;
		int16 animationFrames;

		a->_currentFacing = (_d.attacker->getWorldLocation() - a->getLocation()).quickDir();

		if (a->_appearance != nullptr &&
		    a->isActionAvailable(kActionKnockedDown, a->_currentFacing)) {
			a->setAction(kActionKnockedDown, 0);
			animationFrames = a->animationFrames(kActionKnockedDown, a->_currentFacing);

			//  Set this flag to indicate that the animation is actually
			//  being played
			_flags |= kMfNextAnim;
		} else {
			animationFrames = 6;

			//  Clear this flag to indicate that the animation is not
			//  being played
			_flags &= ~kMfNextAnim;
		}

		a->setActionPoints(animationFrames + 1);

		if (g_vm->_rnd->getRandomNumber(1)) {
			//  Calculate the new position to knock the actor back to
			newLoc += dirTable[(a->_currentFacing - 4) & 0x7];
			newLoc.z = tileSlopeHeight(newLoc, a, &sti);

			//  If the actor is not blocked, move him back
			if (!checkBlocked(a, newLoc)) {
				a->move(newLoc);
				setObjectSurface(a, sti);
			}
		}

		_flags &= ~kMfReset;
	} else {
		//  If the actors appearance becomes NULL, make sure this action
		//  no longer depends upon the animation
		if ((_flags & kMfNextAnim) && a->_appearance == nullptr)
			_flags &= ~kMfNextAnim;

		if (_flags & kMfNextAnim) {
			if (a->nextAnimationFrame())
				remove();
		} else
			remove();
	}
}

//-----------------------------------------------------------------------
//  Generic offensive melee code.  Called by twoHandedSwingAction()
//	and oneHandedSwingAction()

void MotionTask::offensiveMeleeAction() {
	Actor *a = (Actor *)_object;

	//  Turn until facing the target
	if (a->_currentFacing != _direction)
		a->turn(_direction);
	else {
		//  If the actors appearance becomes NULL, make sure this action
		//  no longer depends upon the animation
		if ((_flags & kMfNextAnim) && a->_appearance == nullptr)
			_flags &= ~kMfNextAnim;

		//  If the action counter has reached zero, use the weapon on
		//  the target
		if (actionCounter == 0) {
			GameObject *weapon;

			weapon = a->offensiveObject();
			if (weapon)
				weapon->strike(a->thisID(), _targetObj->thisID());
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
//  Generic magic weapon code.  Called by useWandAction().

void MotionTask::useMagicWeaponAction() {
	Actor *a = (Actor *)_object;

	//  Turn until facing the target
	if (a->_currentFacing != _direction)
		a->turn(_direction);
	else {
		//  If the actors appearance becomes NULL, make sure this action
		//  no longer depends upon the animation
		if ((_flags & kMfNextAnim) && a->_appearance == nullptr)
			_flags &= ~kMfNextAnim;

		//  If the action counter has reached zero, get a spell and
		//  use it
		if (actionCounter == 0) {
			GameObject *magicWeapon;

			magicWeapon = a->offensiveObject();

			if (magicWeapon != nullptr && magicWeapon->IDChild() != Nothing) {
				GameObject *spell;
				SkillProto *spellProto;

				spell = GameObject::objectAddress(magicWeapon->IDChild());
				spellProto = (SkillProto *)spell->proto();

				assert(spellProto->containmentSet() & ProtoObj::kIsSkill);

				//  use the spell
				spellProto->implementAction(spellProto->getSpellID(), magicWeapon->thisID(),
				                            _targetObj->thisID());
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
//	Generic defensive melee code.  Called by twoHandedParryAction(),
//	oneHandedParryAction() and shieldParryAction().

void MotionTask::defensiveMeleeAction() {
	Actor *a = (Actor *)_object;
	MotionTask *attackerMotion = _d.attacker->_moveTask;

	//  Determine if the blocking action has been initiated
	if (!(_d.defenseFlags & kDfBlocking)) {
		//  If the attacker is not attacking, we're done
		if (attackerMotion == nullptr || !attackerMotion->isMeleeAttack()) {
			a->setInterruptablity(true);
			remove();
			return;
		}

		//  turn towards attacker
		if (a->_currentFacing != _direction)
			a->turn(_direction);

		//  If the strike is about to land start the blocking motion
		if (attackerMotion->framesUntilStrike() <= 1)
			_d.defenseFlags |= kDfBlocking;
	} else {
		//  If the actors appearance becomes NULL, make sure this action
		//  no longer depends upon the animation
		if ((_flags & kMfNextAnim) && a->_appearance == nullptr)
			_flags &= ~kMfNextAnim;

		//  Run through the animation frames
		if (!(_flags & kMfNextAnim) || a->nextAnimationFrame()) {
			//  Wait for the attacker's attack
			if (attackerMotion == nullptr || !attackerMotion->isMeleeAttack()) {
				a->setInterruptablity(true);
				remove();
			}
		}
	}
}

//-----------------------------------------------------------------------
//	Routine to update positions of all moving objects using MotionTasks

} // namespace Saga2
