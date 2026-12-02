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

void MotionTask::read(Native::InSaveFile *in) {
	ObjectID objectID;

	//  Restore the motion type and previous motion type
	_motionType = in->readByte();
	_prevMotionType = in->readByte();

	//  Restore the thread ID
	_thread = in->readSint16LE();

	//  Restore the motion flags
	_flags = in->readUint16LE();

	//  Get the object ID
	objectID = in->readUint16LE();

	//  Convert the object ID to and object address
	_object = objectID != Nothing ? GameObject::objectAddress(objectID) : nullptr;

	//  If the object is an actor, plug this motion task into the actor
	if (_object && isActor(_object))
		((Actor *)_object)->_moveTask = this;

	if (_motionType == kMotionTypeWalk || _prevMotionType == kMotionTypeWalk) {
		//  Restore the target _data.locations
		_immediateLocation.load(in);
		_finalTarget.load(in);

		//  If there is a tether restore it
		if (_flags & kMfTethered) {
			_tetherMinU = in->readSint16LE();
			_tetherMinV = in->readSint16LE();
			_tetherMaxU = in->readSint16LE();
			_tetherMaxV = in->readSint16LE();
		}

		//  Restore the direction
		_direction = in->readByte();

		//  Restore the path index and path count
		_pathIndex = in->readSint16LE();
		_pathCount = in->readSint16LE();
		_runCount = in->readSint16LE();

		//  Restore the action counter if needed
		if (_flags & kMfAgitated)
			actionCounter = in->readSint16LE();

		//  If there were valid path way points, restore those
		if (_pathIndex >= 0 && _pathIndex < _pathCount) {
			int16 wayPointIndex = _pathIndex;

			while (wayPointIndex < _pathCount) {
				_pathList[wayPointIndex].load(in);

				wayPointIndex++;
			}
		}

		//  If this motion task previously had a path finding request
		//  it must be restarted
		_pathFindTask = nullptr;
	}

	if (archivesBallistics()) {
		//  Restore the velocity
		_velocity.load(in);

		//  Restore other ballistic motion variables
		_steps = in->readSint16LE();
		_uFrac = in->readSint16LE();
		_vFrac = in->readSint16LE();
		_uErrorTerm = in->readSint16LE();
		_vErrorTerm = in->readSint16LE();

		if (_motionType == kMotionTypeShot) {
			ObjectID _targetObjID, enactorID;

			_targetObjID = in->readUint16LE();

			_targetObj = _targetObjID ? GameObject::objectAddress(_targetObjID) : nullptr;

			enactorID = in->readUint16LE();

			_o.enactor =
			    enactorID != Nothing ? (Actor *)GameObject::objectAddress(enactorID) : nullptr;
		}
	} else if (archivesLadder()) {
		_immediateLocation.load(in);
	} else if (_motionType == kMotionTypeJump) {
		_velocity.load(in);
	} else if (_motionType == kMotionTypeTurn) {
		_direction = in->readByte();
	} else if (_motionType == kMotionTypeGive) {
		ObjectID id = in->readUint16LE();
		_targetObj = id != Nothing ? GameObject::objectAddress(id) : nullptr;
	} else if (_motionType == kMotionTypeWait) {
		actionCounter = in->readSint16LE();
	} else if (archivesObjectAction()) {
		ObjectID directObjID = in->readUint16LE();
		_o.directObject = directObjID != Nothing ? GameObject::objectAddress(directObjID) : nullptr;

		_direction = in->readByte();

		if (archivesIndirectObject()) {
			ObjectID indirectObjID = in->readUint16LE();
			_o.indirectObject =
			    indirectObjID != Nothing ? GameObject::objectAddress(indirectObjID) : nullptr;
		} else {
			if (archivesActiveItem()) {
				ActiveItemID tai(in->readSint16LE());
				_o.TAI = tai != NoActiveItem ? ActiveItem::activeItemAddress(tai) : nullptr;
			}

			if (archivesLocation()) {
				_targetLoc.load(in);
			}
		}
	} else if (_motionType == kMotionTypeUseTAI) {
		ActiveItemID tai(in->readSint16LE());
		_o.TAI = tai != NoActiveItem ? ActiveItem::activeItemAddress(tai) : nullptr;

		_direction = in->readByte();
	} else if (archivesAttack()) {
		ObjectID _targetObjID;

		//  Restore the direction
		_direction = in->readByte();

		//  Restore the combat motion type
		_combatMotionType = in->readByte();

		//  Get the target object ID
		_targetObjID = in->readUint16LE();

		//  Convert the target object ID to a pointer
		_targetObj = _targetObjID != Nothing ? GameObject::objectAddress(_targetObjID) : nullptr;

		if (_motionType == kMotionTypeCastSpell) {
			SpellID sid;
			ObjectID toid;
			ActiveItemID ttaid;

			//  restore the spell prototype
			warning("MotionTask::read: Check SpellID size");
			sid = (SpellID)in->readUint32LE();
			_spellObj = sid != kNullSpell ? skillProtoFromID(sid) : nullptr;

			//  restore object target
			toid = in->readUint16LE();
			_targetObj = toid != Nothing ? GameObject::objectAddress(toid) : nullptr;

			//  restore TAG target
			ttaid = in->readSint16LE();
			_targetTAG = ttaid != NoActiveItem ? ActiveItem::activeItemAddress(ttaid) : nullptr;

			//  restore _data.location target
			_targetLoc.load(in);
		}

		//  Restore the action counter
		actionCounter = in->readSint16LE();
	} else if (archivesParry()) {
		ObjectID attackerID, defensiveObjID;

		//  Restore the direction
		_direction = in->readByte();

		//  Get the attacker's and defensive object's IDs
		attackerID = in->readByte();
		defensiveObjID = in->readByte();

		//  Convert IDs to pointers
		_d.attacker =
		    attackerID != Nothing ? (Actor *)GameObject::objectAddress(attackerID) : nullptr;

		_d.defensiveObj =
		    defensiveObjID != Nothing ? GameObject::objectAddress(defensiveObjID) : nullptr;

		//  Restore the defense flags
		_d.defenseFlags = in->readByte();

		//  Restore the action counter
		actionCounter = in->readSint16LE();

		if (_motionType == kMotionTypeOneHandedParry) {
			//  Restore the combat sub-motion type
			_combatMotionType = in->readByte();
		}
	} else if (archivesHit()) {
		ObjectID attackerID;

		//  Get the attacker's ID
		attackerID = in->readUint16LE();

		//  Convert ID to pointer
		_d.attacker =
		    attackerID != Nothing ? (Actor *)GameObject::objectAddress(attackerID) : nullptr;

		//  Restore the action counter
		actionCounter = in->readSint16LE();
	}
}

//-----------------------------------------------------------------------
//	Return the number of bytes needed to archive this MotionTask

int32 MotionTask::archiveSize() {
	int32 size = 0;

	size = sizeof(_motionType) + sizeof(_prevMotionType) + sizeof(_thread) + sizeof(_flags) +
	       sizeof(ObjectID); //  object

	if (_motionType == kMotionTypeWalk || _prevMotionType == kMotionTypeWalk) {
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
	} else if (_motionType == kMotionTypeUseTAI) {
		if (_o.TAI != nullptr)
			out->writeSint16LE(_o.TAI->thisID());
		else
			out->writeSint16LE(NoActiveItem.val);

		out->writeByte(_direction);
	} else if (archivesAttack()) {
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

	} else if (archivesParry()) {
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
