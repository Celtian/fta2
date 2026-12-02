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

void MotionTask::turn(Actor &obj, Direction dir) {
	assert(dir < 8);

	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&obj)) != nullptr) {
		mt->_direction = dir;
		mt->_motionType = kMotionTypeTurn;
		mt->_flags = kMfReset;
	}
}

//-----------------------------------------------------------------------
//	This initiates a motion task for turning an actor

void MotionTask::turnTowards(Actor &obj, const TilePoint &where) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&obj)) != nullptr) {
		mt->_direction = (where - obj.getLocation()).quickDir();
		mt->_motionType = kMotionTypeTurn;
		mt->_flags = kMfReset;
	}
}

//-----------------------------------------------------------------------
//	This initiates a motion task for going through the motions of giving
//	an object to another actor

void MotionTask::give(Actor &actor, Actor &givee) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&actor)) != nullptr) {
		mt->_targetObj = &givee;
		mt->_motionType = kMotionTypeGive;
		mt->_flags = kMfReset;
	}
}

//-----------------------------------------------------------------------
//	This initiates a motion task for throwing an object

void MotionTask::throwObject(GameObject &obj, const TilePoint &velocity) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&obj)) != nullptr) {
		if (obj.isMissile())
			obj._data.missileFacing = kMissileNoFacing;
		mt->_velocity = velocity;
		mt->_motionType = kMotionTypeThrown;
	}
}

//-----------------------------------------------------------------------
//	This function is intended to allow the character to throw an object
//	to a specific point. It is in no way functional yet.

//  REM: we need to know if we are indoors or outdoors!
//  REM: we need to know celing height!!!

void MotionTask::throwObjectTo(GameObject &obj, const TilePoint &where) {
	MotionTask *mt;
	const int16 turns = 15;

	if ((mt = g_vm->_mTaskList->newTask(&obj)) != nullptr) {
		if (obj.isMissile())
			obj._data.missileFacing = kMissileNoFacing;
		mt->calcVelocity(where - obj.getLocation(), turns);
		mt->_motionType = kMotionTypeThrown;
	}
}

//-----------------------------------------------------------------------
//	This function initiates a ballistic motion towards a specified target
//	_data.location at a specified horizontal speed.

void MotionTask::shootObject(GameObject &obj, Actor &doer, GameObject &target, int16 speed) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&obj)) != nullptr) {
		TilePoint _targetLoc = target.getLocation();

		_targetLoc.z += target.proto()->height / 2;

		TilePoint vector = _targetLoc - obj.getLocation();
		int16 turns = MAX(vector.quickHDistance() / speed, 1);

		if (isActor(&target)) {
			Actor *targetActor = (Actor *)&target;

			if (targetActor->_moveTask != nullptr) {
				MotionTask *targetMotion = targetActor->_moveTask;

				if (targetMotion->_motionType == kMotionTypeWalk)
					vector += targetMotion->_velocity * turns;
			}
		}

		mt->calcVelocity(vector, turns);

		if (obj.isMissile())
			obj._data.missileFacing = missileDir(mt->_velocity);

		mt->_motionType = kMotionTypeShot;
		mt->_o.enactor = &doer;
		mt->_targetObj = &target;
	}
}

//-----------------------------------------------------------------------
//	Walk to a specific point, using pathfinding.

void MotionTask::walkTo(Actor &actor, const TilePoint &target, bool run, bool canAgitate) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&actor)) != nullptr) {
		if (!mt->isReflex() && !actor.isImmobile()) {
			unstickObject(&actor);
			mt->_finalTarget = mt->_immediateLocation = target;
			mt->_motionType = mt->_prevMotionType = kMotionTypeWalk;
			mt->_pathCount = mt->_pathIndex = 0;
			mt->_flags = kMfPathFind | kMfReset;
			mt->_runCount = 12; // # of frames until we can run

			if (run && actor.isActionAvailable(kActionRun))
				mt->_flags |= kMfRequestRun;
			if (canAgitate)
				mt->_flags |= kMfAgitatable;

			RequestPath(mt, getPathFindIQ(&actor));
		}
	}
}

//-----------------------------------------------------------------------
//	Walk to a specific point without pathfinding

void MotionTask::walkToDirect(Actor &actor, const TilePoint &target, bool run, bool canAgitate) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&actor)) != nullptr) {
		if (!mt->isReflex() && !actor.isImmobile()) {
			//  Abort any pending path finding task
			abortPathFind(mt);
			mt->_pathFindTask = nullptr;

			unstickObject(&actor);
			mt->_motionType = mt->_prevMotionType = kMotionTypeWalk;
			mt->_finalTarget = mt->_immediateLocation = target;
			mt->_pathCount = mt->_pathIndex = 0;
			mt->_flags = kMfReset;
			mt->_runCount = 12;

			if (run && actor.isActionAvailable(kActionRun))
				mt->_flags |= kMfRequestRun;
			if (canAgitate)
				mt->_flags |= kMfAgitatable;
		}
	}
}

//-----------------------------------------------------------------------
//	Wander around

void MotionTask::wander(Actor &actor, bool run) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&actor)) != nullptr) {
		if (!mt->isReflex() && !actor.isImmobile()) {
			//  Abort any pending path finding task
			abortPathFind(mt);
			mt->_pathFindTask = nullptr;

			unstickObject(&actor);
			mt->_motionType = mt->_prevMotionType = kMotionTypeWalk;
			mt->_immediateLocation = Nowhere;
			mt->_pathCount = mt->_pathIndex = 0;
			mt->_flags = kMfReset | kMfWandering;
			mt->_runCount = 12;

			if (run && actor.isActionAvailable(kActionRun))
				mt->_flags |= kMfRequestRun;

			RequestWanderPath(mt, getPathFindIQ(&actor));
		}
	}
}

//-----------------------------------------------------------------------
//	Wander around within a tether region

void MotionTask::tetheredWander(Actor &actor, const TileRegion &tetherReg, bool run) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&actor)) != nullptr) {
		if (!mt->isReflex() && !actor.isImmobile()) {
			//  Abort any pending path finding task
			abortPathFind(mt);
			mt->_pathFindTask = nullptr;

			unstickObject(&actor);
			mt->_motionType = mt->_prevMotionType = kMotionTypeWalk;
			mt->_immediateLocation = Nowhere;
			mt->_tetherMinU = tetherReg.min.u;
			mt->_tetherMinV = tetherReg.min.v;
			mt->_tetherMaxU = tetherReg.max.u;
			mt->_tetherMaxV = tetherReg.max.v;
			mt->_pathCount = mt->_pathIndex = 0;
			mt->_flags = kMfReset | kMfWandering | kMfTethered;
			mt->_runCount = 12;

			if (run && actor.isActionAvailable(kActionRun))
				mt->_flags |= kMfRequestRun;

			RequestWanderPath(mt, getPathFindIQ(&actor));
		}
	}
}

//-----------------------------------------------------------------------
//	Create a climb up ladder motion task.

void MotionTask::upLadder(Actor &actor) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&actor)) != nullptr) {
		if (mt->_motionType != kMotionTypeClimbUp) {
			mt->_motionType = kMotionTypeClimbUp;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Create a climb down ladder motion task.

void MotionTask::downLadder(Actor &actor) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&actor)) != nullptr) {
		if (mt->_motionType != kMotionTypeClimbDown) {
			mt->_motionType = kMotionTypeClimbDown;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Create a talk motion task.

void MotionTask::talk(Actor &actor) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&actor)) != nullptr) {
		if (mt->_motionType != kMotionTypeTalk) {
			mt->_motionType = kMotionTypeTalk;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Begin a jump. REM: This should probably have a parameter for jumping
//	forward, backward, etc.

void MotionTask::jump(Actor &actor) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&actor)) != nullptr) {
		if (mt->_motionType != kMotionTypeThrown) {
			mt->_velocity.z = 10;
			mt->_motionType = kMotionTypeJump;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Don't move -- simply eat some time

void MotionTask::wait(Actor &a) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeWait) {
			mt->_motionType = kMotionTypeWait;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Use an object

void MotionTask::useObject(Actor &a, GameObject &dObj) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeUseObject) {
			mt->_motionType = kMotionTypeUseObject;
			mt->_o.directObject = &dObj;
			mt->_flags = kMfReset;
			if (isPlayerActor(&a))
				mt->_flags |= kMfPrivledged;
		}
	}
}

//-----------------------------------------------------------------------
//	Use one object on another

void MotionTask::useObjectOnObject(Actor &a, GameObject &dObj, GameObject &target) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeUseObjectOnObject) {
			mt->_motionType = kMotionTypeUseObjectOnObject;
			mt->_o.directObject = &dObj;
			mt->_o.indirectObject = &target;
			mt->_flags = kMfReset;
			if (isPlayerActor(&a))
				mt->_flags |= kMfPrivledged;
		}
	}
}

//-----------------------------------------------------------------------
//	Use an object on a TAI

void MotionTask::useObjectOnTAI(Actor &a, GameObject &dObj, ActiveItem &target) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeUseObjectOnTAI) {
			mt->_motionType = kMotionTypeUseObjectOnTAI;
			mt->_o.directObject = &dObj;
			mt->_o.TAI = &target;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Use on object on a TilePoint

void MotionTask::useObjectOnLocation(Actor &a, GameObject &dObj, const Location &target) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeUseObjectOnLocation) {
			mt->_motionType = kMotionTypeUseObjectOnLocation;
			mt->_o.directObject = &dObj;
			mt->_targetLoc = target;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Use a TAI

void MotionTask::useTAI(Actor &a, ActiveItem &dTAI) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeUseTAI) {
			mt->_motionType = kMotionTypeUseTAI;
			mt->_o.TAI = &dTAI;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Drop an object

void MotionTask::dropObject(Actor &a, GameObject &dObj, const Location &loc, int16 num) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeDropObject) {
			mt->_motionType = kMotionTypeDropObject;
			mt->_o.directObject = &dObj;
			mt->_targetLoc = loc;
			mt->_flags = kMfReset;
			mt->moveCount = num;
		}
	}
}

//-----------------------------------------------------------------------
//	Drop one object on another

void MotionTask::dropObjectOnObject(Actor &a, GameObject &dObj, GameObject &target, int16 num) {
	MotionTask *mt;

	//  If actor is dropping object on himself, and object is already
	//  in actor's container then consider it a "use" (if the object
	//  is of the correct type).

	if (isActor(&target) && isPlayerActor((Actor *)&target) && dObj.IDParent() == target.thisID() &&
	    !(dObj.proto()->containmentSet() & ProtoObj::kIsContainer)) {
		useObject(a, dObj);
		return;
	}

	//  Otherwise, drop it on the object

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeDropObjectOnObject) {
			mt->_motionType = kMotionTypeDropObjectOnObject;
			mt->_o.directObject = &dObj;
			mt->_o.indirectObject = &target;
			mt->_flags = kMfReset;
			mt->moveCount = num;
		}
	}
}

//-----------------------------------------------------------------------
//	Drop an object on a TAI

void MotionTask::dropObjectOnTAI(Actor &a, GameObject &dObj, ActiveItem &target,
                                 const Location &loc) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeDropObjectOnTAI) {
			mt->_motionType = kMotionTypeDropObjectOnTAI;
			mt->_o.directObject = &dObj;
			mt->_o.TAI = &target;
			mt->_targetLoc = loc;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Determine if this MotionTask is a reflex ( motion over which an actor
//	has no control )

bool MotionTask::isReflex() {
	return _motionType == kMotionTypeThrown || _motionType == kMotionTypeFall ||
	       _motionType == kMotionTypeLand || _motionType == kMotionTypeAcceptHit ||
	       _motionType == kMotionTypeFallDown || _motionType == kMotionTypeDie;
}

//  Offensive combat actions

//-----------------------------------------------------------------------
//	Initiate a two-handed swing

void MotionTask::twoHandedSwing(Actor &a, GameObject &target) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeTwoHandedSwing) {
			mt->_motionType = kMotionTypeTwoHandedSwing;
			mt->_targetObj = &target;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Initiate a one-handed swing

void MotionTask::oneHandedSwing(Actor &a, GameObject &target) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeOneHandedSwing) {
			mt->_motionType = kMotionTypeOneHandedSwing;
			mt->_targetObj = &target;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Initiate a fire bow motion

void MotionTask::fireBow(Actor &a, GameObject &target) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeFireBow) {
			mt->_motionType = kMotionTypeFireBow;
			mt->_targetObj = &target;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Initiate a cast spell motion

void MotionTask::castSpell(Actor &a, SkillProto &spell, GameObject &target) {
	MotionTask *mt;
	motionTypes type = (spellBook[spell.getSpellID()].getManaType() == ksManaIDSkill)
	                       ? kMotionTypeGive
	                       : kMotionTypeCastSpell;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != type) {
			mt->_motionType = type;
			mt->_spellObj = &spell;
			mt->_targetObj = &target;
			mt->_flags = kMfReset;
			mt->_direction = (mt->_targetObj->getLocation() - a.getLocation()).quickDir();
			if (isPlayerActor(&a))
				mt->_flags |= kMfPrivledged;
		}
	}
}

void MotionTask::castSpell(Actor &a, SkillProto &spell, Location &target) {
	MotionTask *mt;
	motionTypes type = (spellBook[spell.getSpellID()].getManaType() == ksManaIDSkill)
	                       ? kMotionTypeGive
	                       : kMotionTypeCastSpell;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != type) {
			mt->_motionType = type;
			mt->_spellObj = &spell;
			mt->_targetLoc = target; // target;
			mt->_flags = kMfReset | kMfLocTarg;
			mt->_direction = (target - a.getLocation()).quickDir();
			if (isPlayerActor(&a))
				mt->_flags |= kMfPrivledged;
		}
	}
}

void MotionTask::castSpell(Actor &a, SkillProto &spell, ActiveItem &target) {
	MotionTask *mt;
	motionTypes type = (spellBook[spell.getSpellID()].getManaType() == ksManaIDSkill)
	                       ? kMotionTypeGive
	                       : kMotionTypeCastSpell;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != type) {
			Location loc;
			assert(target._data.itemType == kActiveTypeInstance);
			mt->_motionType = type;
			mt->_spellObj = &spell;
			mt->_targetTAG = &target;
			loc = Location(target._data.instance.u << kTileUVShift,
			               target._data.instance.v << kTileUVShift, target._data.instance.h,
			               a.world()->thisID());
			mt->_targetLoc = loc; // target;
			mt->_flags = kMfReset | kMfTAGTarg;
			mt->_direction = (loc - a.getLocation()).quickDir();
			if (isPlayerActor(&a))
				mt->_flags |= kMfPrivledged;
		}
	}
}

//-----------------------------------------------------------------------
//	Initiate a use wand motion

void MotionTask::useWand(Actor &a, GameObject &target) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeUseWand) {
			mt->_motionType = kMotionTypeUseWand;
			mt->_targetObj = &target;
			mt->_flags = kMfReset;
		}
	}
}

//  Defensive combat actions

//-----------------------------------------------------------------------
//	Initiate a two-handed parry

void MotionTask::twoHandedParry(Actor &a, GameObject &weapon, Actor &opponent) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeTwoHandedParry) {
			mt->_motionType = kMotionTypeTwoHandedParry;
			mt->_d.attacker = &opponent;
			mt->_d.defensiveObj = &weapon;
		}
		mt->_flags = kMfReset;
		mt->_d.defenseFlags = 0;
	}
}

//-----------------------------------------------------------------------
//	Initiate a one-handed parry

void MotionTask::oneHandedParry(Actor &a, GameObject &weapon, Actor &opponent) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeOneHandedParry) {
			mt->_motionType = kMotionTypeOneHandedParry;
			mt->_d.attacker = &opponent;
			mt->_d.defensiveObj = &weapon;
		}
		mt->_flags = kMfReset;
		mt->_d.defenseFlags = 0;
	}
}

//-----------------------------------------------------------------------
//	Initiate a shield parry

void MotionTask::shieldParry(Actor &a, GameObject &shield, Actor &opponent) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeShieldParry) {
			mt->_motionType = kMotionTypeShieldParry;
			mt->_d.attacker = &opponent;
			mt->_d.defensiveObj = &shield;
		}
		mt->_flags = kMfReset;
		mt->_d.defenseFlags = 0;
	}
}

//-----------------------------------------------------------------------
//	Initiate a dodge

void MotionTask::dodge(Actor &a, Actor &opponent) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeDodge) {
			mt->_motionType = kMotionTypeDodge;
			mt->_d.attacker = &opponent;
		}
		mt->_flags = kMfReset;
		mt->_d.defenseFlags = 0;
	}
}

//  Other combat actions

//-----------------------------------------------------------------------
//	Initiate an accept hit motion

void MotionTask::acceptHit(Actor &a, Actor &opponent) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeAcceptHit) {
			mt->_motionType = kMotionTypeAcceptHit;
			mt->_d.attacker = &opponent;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Initiate a fall down motion

void MotionTask::fallDown(Actor &a, Actor &opponent) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeFallDown) {
			mt->_motionType = kMotionTypeFallDown;
			mt->_d.attacker = &opponent;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Initiate a die motion

void MotionTask::die(Actor &a) {
	MotionTask *mt;

	if ((mt = g_vm->_mTaskList->newTask(&a)) != nullptr) {
		if (mt->_motionType != kMotionTypeDie) {
			mt->_motionType = kMotionTypeDie;
			mt->_flags = kMfReset;
		}
	}
}

//-----------------------------------------------------------------------
//	Determine if this MotionTask is a defensive motion

bool MotionTask::isDefense() {
	return _motionType == kMotionTypeOneHandedParry || _motionType == kMotionTypeTwoHandedParry ||
	       _motionType == kMotionTypeShieldParry || _motionType == kMotionTypeDodge;
}

//-----------------------------------------------------------------------
//	Determine if this MotionTask is an offensive motion

bool MotionTask::isAttack() {
	return isMeleeAttack() || _motionType == kMotionTypeFireBow ||
	       _motionType == kMotionTypeCastSpell || _motionType == kMotionTypeUseWand;
}

//-----------------------------------------------------------------------
//	Determine if this MotionTask is an offensive melee motion

bool MotionTask::isMeleeAttack() {
	return _motionType == kMotionTypeOneHandedSwing || _motionType == kMotionTypeTwoHandedSwing;
}

//-----------------------------------------------------------------------
//	Determine if this MotionTask is a walk motion

bool MotionTask::isWalk() { return _prevMotionType == kMotionTypeWalk; }

//-----------------------------------------------------------------------
//	Return the wandering tether region

TileRegion MotionTask::getTether() {
	TileRegion reg;

	if (_flags & kMfTethered) {
		reg.min = TilePoint(_tetherMinU, _tetherMinV, 0);
		reg.max = TilePoint(_tetherMaxU, _tetherMaxV, 0);
	} else {
		reg.min = Nowhere;
		reg.max = Nowhere;
	}

	return reg;
}

//-----------------------------------------------------------------------
//	If the target has changed position since the last path find started,
//  then call this function.

void MotionTask::changeTarget(const TilePoint &newPos, bool run) {
	if (_prevMotionType == kMotionTypeWalk) {
		uint16 oldFlags = _flags;

		abortPathFind(this);

		_finalTarget = _immediateLocation = newPos;
		_pathCount = _pathIndex = 0;

		_flags = kMfPathFind | kMfReset;
		if (oldFlags & kMfAgitatable)
			_flags |= kMfAgitatable;

		//  Set run flag if requested
		if (run
		    //  Check if actor capable of running...
		    && ((Actor *)_object)->isActionAvailable(kActionRun))

			_flags |= kMfRequestRun;
		else
			_flags &= ~kMfRequestRun;

		RequestPath(this, getPathFindIQ(_object));
	}
}

//-----------------------------------------------------------------------
//	If the target has changed position since the walk/run started, then
//	call this function.

void MotionTask::changeDirectTarget(const TilePoint &newPos, bool run) {
	if (_prevMotionType == kMotionTypeWalk) {
		_prevMotionType = kMotionTypeWalk;

		_finalTarget = _immediateLocation = newPos;

		//  Reset motion task
		_flags |= kMfReset;
		_flags &= ~kMfPathFind;

		//  Set run flag if requested
		if (run
		    //  Check if actor capable of running...
		    && ((Actor *)_object)->isActionAvailable(kActionRun))

			_flags |= kMfRequestRun;
		else
			_flags &= ~kMfRequestRun;
	}
}

//  Cancel actor movement if walking...
void MotionTask::finishWalk() {
	//  If the actor is in a running state
	if (_motionType == kMotionTypeWalk) {
		remove();
		//  If there is currently a path finding request, abort it.
		/*      abortPathFind( this );

		            //  Simply set actor's target _data.location to "here".
		        _finalTarget = _immediateLocation = _object->getLocation();
		        _pathList[0] = _finalTarget;
		        flags = kMfReset;
		        _pathCount = 0;
		        _pathIndex = 0;*/
	}
}

//  Cancel actor movement if talking...
void MotionTask::finishTalking() {
	if (_motionType == kMotionTypeTalk) {
		if (isActor(_object)) {
			Actor *a = (Actor *)_object;
			if (a->_currentAnimation != kActionStand)
				a->setAction(kActionStand, 0);
		}
		remove();
	}
}

//-----------------------------------------------------------------------
//	Handle actions for characters and objects in free-fall

} // namespace Saga2
