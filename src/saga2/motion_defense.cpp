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

int16 MotionTask::startDefenseAnimation(int16 action, bool anyDirection, uint8 facing,
										int16 fallback) {
	Actor *a = (Actor *)_object;
	if (!a->_appearance || !a->isActionAvailable(action, anyDirection)) {
		_flags &= ~kMfNextAnim;
		return fallback;
	}
	a->setAction(action, 0);
	const int16 frames = a->animationFrames(action, facing);
	_flags |= kMfNextAnim;
	return frames;
}

void MotionTask::parryAction(int16 action, int16 fallback) {
	if (_flags & kMfReset) {
		auto *actor = static_cast<Actor *>(_object);
		_direction = (_d.attacker->getLocation() - actor->getLocation()).quickDir();
		if (action == kActionParryHigh)
			_combatMotionType = kOneHandedParryHigh;

		const int16 frames = startDefenseAnimation(action, false, _direction, fallback);
		actor->setActionPoints(computeTurnFrames(actor->_currentFacing, _direction) + frames + 1);
		_flags &= ~kMfReset;
	}
	defensiveMeleeAction();
}

void MotionTask::twoHandedParryAction() {
	parryAction(kActionTwoHandParry, 2);
}

void MotionTask::oneHandedParryAction() {
	parryAction(kActionParryHigh, 2);
}

void MotionTask::shieldParryAction() {
	parryAction(kActionShieldParry, 1);
}

//-----------------------------------------------------------------------
//	Handle dodging motions

void MotionTask::advanceCombatAnimation(int16 decrementLimit) {
	Actor *a = (Actor *)_object;
	if (_flags & kMfNextAnim) {
		if (a->nextAnimationFrame()) {
			remove();
			return;
		}
		if (actionCounter >= decrementLimit)
			actionCounter--;
		return;
	}
	if (actionCounter > 0)
		actionCounter--;
	else
		remove();
}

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

			animationFrames =
				startDefenseAnimation(kActionJumpUp, bool(a->_currentFacing), a->_currentFacing, 3);

			actionCounter = animationFrames - 1;
			a->setActionPoints(animationFrames + 1);

			_flags &= ~kMfReset;
		}
	} else {
		//  If the actors appearance becomes NULL, make sure this action
		//  no longer depends upon the animation
		if ((_flags & kMfNextAnim) && a->_appearance == nullptr)
			_flags &= ~kMfNextAnim;

		advanceCombatAnimation(1);
	}
}

//-----------------------------------------------------------------------
//	Handle accept hit motions

void MotionTask::updateDefenseAnimationAvailability(const Actor &actor) {
	if (actor._appearance == nullptr)
		_flags &= ~kMfNextAnim;
}

void MotionTask::reactToHit(int16 action, int16 fallback, bool testLandingHeight) {
	auto *actor = static_cast<Actor *>(_object);
	if (!(_flags & kMfReset)) {
		updateDefenseAnimationAvailability(*actor);
		if (!(_flags & kMfNextAnim) || actor->nextAnimationFrame())
			remove();
		return;
	}

	TilePoint destination = actor->getLocation();
	actor->_currentFacing = (_d.attacker->getWorldLocation() - actor->getLocation()).quickDir();
	const int16 frames = startDefenseAnimation(action, bool(actor->_currentFacing),
	                                           actor->_currentFacing, fallback);
	actor->setActionPoints(frames + 1);

	if (g_vm->_rnd->getRandomNumber(1)) {
		StandingTileInfo surface;
		destination += dirTable[(actor->_currentFacing - 4) & 0x7];
		if (testLandingHeight)
			destination.z = tileSlopeHeight(destination, actor, &surface);
		if (!checkBlocked(actor, destination)) {
			if (!testLandingHeight)
				destination.z = tileSlopeHeight(destination, actor, &surface);
			actor->move(destination);
			setObjectSurface(actor, surface);
		}
	}
	_flags &= ~kMfReset;
}

void MotionTask::acceptHitAction() {
	reactToHit(kActionHit, 1, false);
}

void MotionTask::fallDownAction() {
	reactToHit(kActionKnockedDown, 6, true);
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

		advanceCombatAnimation(0);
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

		advanceCombatAnimation(0);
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
		updateDefenseAnimationAvailability(*a);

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
