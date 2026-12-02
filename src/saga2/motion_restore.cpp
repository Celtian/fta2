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

void MotionTask::readWalkState(Native::InSaveFile *in) {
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
		readWalkState(in);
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

} // namespace Saga2
