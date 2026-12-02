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

bool MotionTask::matchesMotion(std::initializer_list<uint8> types) const {
	return std::find(types.begin(), types.end(), _motionType) != types.end();
}

bool MotionTask::archivesObjectAction() const {
	return matchesMotion({kMotionTypeUseObject, kMotionTypeUseObjectOnObject,
	                      kMotionTypeUseObjectOnTAI, kMotionTypeUseObjectOnLocation,
	                      kMotionTypeDropObject, kMotionTypeDropObjectOnObject,
	                      kMotionTypeDropObjectOnTAI});
}

bool MotionTask::archivesAttack() const {
	return matchesMotion({kMotionTypeTwoHandedSwing, kMotionTypeOneHandedSwing, kMotionTypeFireBow,
	                      kMotionTypeCastSpell, kMotionTypeUseWand});
}

bool MotionTask::archivesParry() const {
	return matchesMotion(
	    {kMotionTypeTwoHandedParry, kMotionTypeOneHandedParry, kMotionTypeShieldParry});
}

bool MotionTask::archivesHit() const {
	return matchesMotion({kMotionTypeDodge, kMotionTypeAcceptHit, kMotionTypeFallDown});
}

bool MotionTask::archivesIndirectObject() const {
	return matchesMotion({kMotionTypeUseObjectOnObject, kMotionTypeDropObjectOnObject});
}

bool MotionTask::archivesActiveItem() const {
	return matchesMotion({kMotionTypeUseObjectOnTAI, kMotionTypeDropObjectOnTAI});
}

bool MotionTask::archivesLocation() const {
	return matchesMotion(
	    {kMotionTypeUseObjectOnLocation, kMotionTypeDropObject, kMotionTypeDropObjectOnTAI});
}

bool MotionTask::archivesBallistics() const {
	return matchesMotion({kMotionTypeThrown, kMotionTypeShot});
}

bool MotionTask::archivesLadder() const {
	return matchesMotion({kMotionTypeClimbUp, kMotionTypeClimbDown});
}

int32 MotionTask::walkArchiveSize() {
	int32 size = 0;
		size += sizeof(_immediateLocation) + sizeof(_finalTarget);

		if (_flags & kMfTethered) {
			size += sizeof(_tetherMinU) + sizeof(_tetherMinV) + sizeof(_tetherMaxU) +
			        sizeof(_tetherMaxV);
		}

		size += sizeof(_direction) + sizeof(_pathIndex) + sizeof(_pathCount) + sizeof(_runCount);

		if (_flags & kMfAgitated)
			size += sizeof(actionCounter);

		if (_pathIndex >= 0 && _pathIndex < _pathCount)
			size += sizeof(TilePoint) * (_pathCount - _pathIndex);

		return size;
}

int32 MotionTask::archiveSize() {
	int32 size = 0;

	size = sizeof(_motionType) + sizeof(_prevMotionType) + sizeof(_thread) + sizeof(_flags) +
		   sizeof(ObjectID); //  object

	if (_motionType == kMotionTypeWalk || _prevMotionType == kMotionTypeWalk) {
		size += walkArchiveSize();
	}

	if (archivesBallistics()) {
		size += sizeof(_velocity) + sizeof(_steps) + sizeof(_uFrac) + sizeof(_vFrac) +
		        sizeof(_uErrorTerm) + sizeof(_vErrorTerm);

		if (_motionType == kMotionTypeShot) {
			size += sizeof(ObjectID)    //  _targetObj ID
			        + sizeof(ObjectID); //  enactor ID
		}
	} else if (archivesLadder()) {
		size += sizeof(_immediateLocation);
	} else if (_motionType == kMotionTypeJump) {
		size += sizeof(_velocity);
	} else if (_motionType == kMotionTypeTurn) {
		size += sizeof(_direction);
	} else if (_motionType == kMotionTypeGive) {
		size += sizeof(ObjectID); //  _targetObj ID
	} else if (archivesObjectAction()) {
		size += sizeof(ObjectID) + sizeof(_direction);

		if (archivesIndirectObject()) {
			size += sizeof(ObjectID);
		} else {
			if (archivesActiveItem()) {
				size += sizeof(ActiveItemID);
			}

			if (archivesLocation()) {
				size += sizeof(_targetLoc);
			}
		}
	} else if (_motionType == kMotionTypeUseTAI) {
		size += sizeof(ActiveItemID) + sizeof(_direction);
	} else if (archivesAttack()) {
		size += sizeof(_direction) + sizeof(_combatMotionType) + sizeof(ObjectID); //  _targetObj

		if (_motionType == kMotionTypeCastSpell) {
			size += sizeof(SpellID);      //  _spellObj
			size += sizeof(ObjectID);     //  _targetObj
			size += sizeof(ActiveItemID); //  _targetTAG
			size += sizeof(_targetLoc);   //  _targetLoc
		}

		size += sizeof(actionCounter);

	} else if (archivesParry()) {
		size += sizeof(_direction) + sizeof(ObjectID) //  attacker ID
		        + sizeof(ObjectID)                    //  defensiveObj ID
		        + sizeof(_d.defenseFlags) + sizeof(actionCounter);

		if (_motionType == kMotionTypeOneHandedParry)
			size += sizeof(_combatMotionType);
	} else if (archivesHit()) {
		size += sizeof(ObjectID) //  attacker ID
		        + sizeof(actionCounter);
	}

	return size;
}

void MotionTask::writeWalkState(Native::MemoryWriteStreamDynamic *out) {
	//  Store the target _data.locations
	_immediateLocation.write(out);
	_finalTarget.write(out);

	//  If there is a tether store it
	if (_flags & kMfTethered) {
		out->writeSint16LE(_tetherMinU);
		out->writeSint16LE(_tetherMinV);
		out->writeSint16LE(_tetherMaxU);
		out->writeSint16LE(_tetherMaxV);
	}

	//  Store the direction
	out->writeByte(_direction);

	//  Store the path index and path count
	out->writeSint16LE(_pathIndex);
	out->writeSint16LE(_pathCount);
	out->writeSint16LE(_runCount);

	//  Store the action counter if needed
	if (_flags & kMfAgitated)
		out->writeSint16LE(actionCounter);

	//  If there are valid path way points, store them
	if (_pathIndex >= 0 && _pathIndex < _pathCount) {
		int16 wayPointIndex = _pathIndex;

		while (wayPointIndex < _pathCount) {
			_pathList[wayPointIndex].write(out);

			wayPointIndex++;
		}
	}
}

void MotionTask::writeBallisticState(Native::MemoryWriteStreamDynamic *out) {
	//  Store the velocity
	_velocity.write(out);

	//  Store other ballistic motion variables
	out->writeSint16LE(_steps);
	out->writeSint16LE(_uFrac);
	out->writeSint16LE(_vFrac);
	out->writeSint16LE(_uErrorTerm);
	out->writeSint16LE(_vErrorTerm);

	if (_motionType == kMotionTypeShot) {
		ObjectID _targetObjID, enactorID;

		_targetObjID = _targetObj != nullptr ? _targetObj->thisID() : Nothing;

		out->writeUint16LE(_targetObjID);

		enactorID = _o.enactor != nullptr ? _o.enactor->thisID() : Nothing;

		out->writeUint16LE(enactorID);
	}
}

void MotionTask::writeObjectActionState(Native::MemoryWriteStreamDynamic *out) {
	if (_o.directObject != nullptr)
		out->writeUint16LE(_o.directObject->thisID());
	else
		out->writeUint16LE(Nothing);

	out->writeByte(_direction);

	if (archivesIndirectObject()) {
		if (_o.indirectObject != nullptr)
			out->writeUint16LE(_o.indirectObject->thisID());
		else
			out->writeUint16LE(Nothing);
	} else {
		if (archivesActiveItem()) {
			if (_o.TAI != nullptr)
				out->writeSint16LE(_o.TAI->thisID());
			else
				out->writeSint16LE(NoActiveItem.val);
		}

		if (archivesLocation()) {
			_targetLoc.write(out);
		}
	}
}

void MotionTask::writeAttackState(Native::MemoryWriteStreamDynamic *out) {
	ObjectID _targetObjID;

	//  Store the direction
	out->writeByte(_direction);

	//  Store the combat motion type
	out->writeByte(_combatMotionType);

	//  Convert the target object pointer to an ID
	_targetObjID = _targetObj != nullptr ? _targetObj->thisID() : Nothing;

	//  Store the target object ID
	out->writeUint16LE(_targetObjID);

	if (_motionType == kMotionTypeCastSpell) {
		//  Convert the spell object pointer to an ID

		SpellID sid = _spellObj != nullptr ? _spellObj->getSpellID() : kNullSpell;

		ObjectID toid = _targetObj != nullptr ? _targetObj->thisID() : Nothing;

		ActiveItemID ttaid = _targetTAG != nullptr ? _targetTAG->thisID() : NoActiveItem;

		//  Store the spell prototype
		warning("MotionTask::write: Check SpellID size");
		out->writeUint32LE(sid);

		//  Store object target
		out->writeUint16LE(toid);

		//  Store TAG target
		out->writeSint16LE(ttaid.val);

		//  Store _data.location target
		_targetLoc.write(out);
	}

	//  Store the action counter
	out->writeSint16LE(actionCounter);
}

void MotionTask::writeParryState(Native::MemoryWriteStreamDynamic *out) {
	ObjectID attackerID, defensiveObjID;

	//  Store the direction
	out->writeByte(_direction);

	attackerID = _d.attacker != nullptr ? _d.attacker->thisID() : Nothing;
	defensiveObjID = _d.defensiveObj != nullptr ? _d.defensiveObj->thisID() : Nothing;

	//  Store the attacker's and defensive object's IDs
	out->writeUint16LE(attackerID);
	out->writeUint16LE(defensiveObjID);

	//  Store the defense flags
	out->writeByte(_d.defenseFlags);

	//  Store the action counter
	out->writeSint16LE(actionCounter);

	if (_motionType == kMotionTypeOneHandedParry) {
		//  Store the combat sub-motion type
		out->writeByte(_combatMotionType);
	}
}

void MotionTask::write(Native::MemoryWriteStreamDynamic *out) {
	ObjectID objectID;

	//  Store the motion type and previous motion type
	out->writeByte(_motionType);
	out->writeByte(_prevMotionType);

	//  Store the thread ID
	out->writeSint16LE(_thread);

	//  Store the motion flags
	out->writeUint16LE(_flags);

	//  Convert the object pointer to an object ID
	objectID = _object != nullptr ? _object->thisID() : Nothing;

	//  Store the object ID
	out->writeUint16LE(objectID);

	if (_motionType == kMotionTypeWalk || _prevMotionType == kMotionTypeWalk) {
		writeWalkState(out);
	}

	if (archivesBallistics()) {
		writeBallisticState(out);
	} else if (archivesLadder()) {
		_immediateLocation.write(out);
	} else if (_motionType == kMotionTypeJump) {
		_velocity.write(out);
	} else if (_motionType == kMotionTypeTurn) {
		out->writeByte(_direction);
	} else if (_motionType == kMotionTypeGive) {
		if (_targetObj != nullptr)
			out->writeUint16LE(_targetObj->thisID());
		else
			out->writeUint16LE(Nothing);
	} else if (archivesObjectAction()) {
		writeObjectActionState(out);
	} else if (_motionType == kMotionTypeUseTAI) {
		if (_o.TAI != nullptr)
			out->writeSint16LE(_o.TAI->thisID());
		else
			out->writeSint16LE(NoActiveItem.val);

		out->writeByte(_direction);
	} else if (archivesAttack()) {
		writeAttackState(out);
	} else if (archivesParry()) {
		writeParryState(out);
	} else if (archivesHit()) {
		ObjectID attackerID;

		attackerID = _d.attacker != nullptr ? _d.attacker->thisID() : Nothing;

		//  Store the attacker's ID
		out->writeUint16LE(attackerID);

		//  Store the action counter
		out->writeSint16LE(actionCounter);
	}
}

//-----------------------------------------------------------------------
//	When a motion task is finished, call this function to delete it.

} // namespace Saga2
