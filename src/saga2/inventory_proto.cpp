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
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 *
 * Based on the original sources
 *   Faery Tale II -- The Halls of the Dead
 *   (c) 1993-1996 The Wyrmkeep Entertainment Co.
 */

#include "saga2/saga2.h"
#include "saga2/gdraw.h"
#include "saga2/objects.h"
#include "saga2/grabinfo.h"
#include "saga2/contain.h"
#include "saga2/motion.h"
#include "saga2/player.h"
#include "saga2/script.h"
#include "saga2/document.h"
#include "saga2/magic.h"
#include "saga2/weapons.h"
#include "saga2/spellbuk.h"
#include "saga2/combat.h"
#include "saga2/tile.h"

#include "saga2/methods.r"
#include "saga2/pclass.r"

namespace Saga2 {

extern SpellStuff *spellBook;
extern uint8 identityColors[256];

#ifdef __WATCOMC__
#pragma off(unreferenced);
#endif

extern ObjectSoundFXs *objectSoundFXTable; // the global object sound effects table

#if DEBUG
extern bool massAndBulkCount;
#endif

/* ===================================================================== *
   Functions
 * ===================================================================== */

uint16 InventoryProto::containmentSet() { return kIsTangible; }

bool InventoryProto::takeAction(ObjectID dObj, ObjectID enactor, int16 num) {
	g_vm->_mouseInfo->copyObject(dObj, GrabInfo::kIntDrop, num);
	return true;
}

bool InventoryProto::canDropAt(ObjectID, ObjectID enactor, const Location &loc) {
	assert(enactor != Nothing);

	//  If we're not dropping it onto a world, we're okay
	if (!isWorld(loc._context))
		return true;

	GameObject *enactorPtr = GameObject::objectAddress(enactor);

	//  If we're trying to drop it into a different world or if
	//  we're dropping it more than 4 metatile widths away from the
	//  enactor, fail
	if (enactorPtr->IDParent() != loc._context ||
		(loc - enactorPtr->getLocation()).quickHDistance() > kTileUVSize * kPlatformWidth * 4)
		return false;

	return true;
}

bool InventoryProto::dropAction(ObjectID dObj, ObjectID enactor, const Location &loc, int16 num) {
	assert(loc._context != Nothing);
	assert(dObj != Nothing);
	assert(enactor != Nothing);

	GameObject *dObjPtr = GameObject::objectAddress(dObj);
	Actor *enactorPtr = (Actor *)GameObject::objectAddress(enactor);

	/*      //  Determine if we're dropping an object from the actor's hands.
		if ( enactor != loc._context )
		{
			if ( dObj == enactorPtr->rightHandObject )
				enactorPtr->rightHandObject = Nothing;
			if ( dObj == enactorPtr->leftHandObject )
				enactorPtr->leftHandObject = Nothing;
		}
	*/
	//  If this object is on a TAG release it
	if (dObjPtr->_data.currentTAG != NoActiveItem) {
		ActiveItem::activeItemAddress(dObjPtr->_data.currentTAG)->release(enactor, dObj);
		dObjPtr->_data.currentTAG = NoActiveItem;
	}

	if (isWorld(loc._context)) {
		ProtoObj *enactorProto = enactorPtr->proto();
		TilePoint enactorLoc(enactorPtr->getLocation());
		TilePoint vector = loc - enactorLoc;
		GameObject *extractedObj = nullptr;

		//  Split the merged object if needed.
		if (dObjPtr->isMergeable()			//  If mergeable
			&& num < dObjPtr->getExtra()) { //  And not dropping whole pile
			if (num == 0)
				return false; //  If mergeing zero, then do nothing

			extractedObj = dObjPtr->extractMerged(dObjPtr->getExtra() - num);
			if (extractedObj == nullptr)
				return false;

			extractedObj->move(Location(dObjPtr->getLocation(), dObjPtr->IDParent()));
		}

		if (enactorPtr->inReach(loc)) {
			dObjPtr->move(loc);

			//  Make sure the game engine knows that it may scavenge this
			//  object if necessary
			if (!dObjPtr->isImportant())
				dObjPtr->setScavengable(true);
		} else {
			int16 offsetDist = enactorProto->crossSection + crossSection;
			Direction vectorDir = vector.quickDir();
			int16 mapNum = enactorPtr->getMapNum();
			TilePoint startPt = Nowhere;
			int i;

			static const int8 dirOffsetTable[] = {0, 1, -1, 2, -2, 3, -3};

			for (i = 0; i < ARRAYSIZE(dirOffsetTable); i++) {
				TilePoint testPt;
				Direction testDir;

				testDir = (vectorDir + dirOffsetTable[i]) & 0x7;
				testPt = enactorLoc + incDirTable[testDir] * offsetDist;
				testPt.z += enactorProto->height >> 1;
				if (checkBlocked(dObjPtr, mapNum, testPt) == kBlockageNone) {
					startPt = testPt;
					break;
				}
			}

			if (startPt == Nowhere) {
				if (extractedObj != nullptr)
					GameObject::mergeWith(extractedObj, dObjPtr, extractedObj->getExtra());
				return false;
			}

			dObjPtr->move(Location(startPt, loc._context));

			//  Make sure the game engine knows that it may scavenge this
			//  object if necessary
			if (!dObjPtr->isImportant())
				dObjPtr->setScavengable(true);

			MotionTask::throwObjectTo(*dObjPtr, loc);
		}
	} else {
		GameObject *targetObj = GameObject::objectAddress(loc._context);

		return targetObj->acceptInsertionAt(enactor, dObj, loc, num);
	}

	return true;
}

bool InventoryProto::dropOnAction(ObjectID dObj, ObjectID enactor, ActiveItem *target,
								  const Location &loc, int16 num) {
	assert(dObj != Nothing);
	assert(target != nullptr);
	assert(isWorld(loc._context));

	if (drop(dObj, enactor, loc, num)) {
		GameObject *dObjPtr = GameObject::objectAddress(dObj);

		//  If we weren't thrown, try triggering the TAG
		if (!dObjPtr->isMoving() && target->trigger(enactor, dObj))
			dObjPtr->_data.currentTAG = target->thisID();

		return true;
	}

	return false;
}

//  Virtual function to handle the effects of an object being dropped
//  on this object
bool InventoryProto::acceptDropAction(ObjectID dObj, ObjectID enactor, ObjectID droppedObj,
									  int count) {
	GameObject *dropObject = GameObject::objectAddress(droppedObj);
	GameObject *targetObject = GameObject::objectAddress(dObj);
	int mergeState = GameObject::canStackOrMerge(dropObject, targetObject);

	if (mergeState == kCanMerge)
		return targetObject->merge(enactor, droppedObj, count);
	else if (mergeState == kCanStack)
		return targetObject->stack(enactor, droppedObj);

	return ProtoObj::acceptDropAction(dObj, enactor, droppedObj, count);
}

bool InventoryProto::acceptStrikeAction(ObjectID dObj, ObjectID enactor, ObjectID strikingObj,
										uint8) {
	assert(isObject(dObj) || isActor(dObj));
	assert(isActor(enactor));
	assert(isObject(strikingObj) || isActor(strikingObj));

	GameObject *weapon = GameObject::objectAddress(strikingObj);

	return weapon->damage(enactor, dObj);
}

/* ==================================================================== *
   PhysicalContainerProto class
 * ==================================================================== */

// void PhysicalContainerProto::setTotalRows(ContainerView *cv)
//{
//	cv->totalRows =
//
//	};

uint16 PhysicalContainerProto::containmentSet() {
	return InventoryProto::containmentSet() | kIsContainer;
}

bool PhysicalContainerProto::canContain(ObjectID dObj, ObjectID item) {
	GameObject *itemPtr = GameObject::objectAddress(item);
	GameObject *pPtr;

	//  Add recursive check: Make sure that the container isn't already
	//  inside of "item". Do this by looking at all of the ancestors of
	//  dObj and make sure that none of them equal "item".
	for (pPtr = GameObject::objectAddress(dObj); pPtr; pPtr = pPtr->parent()) {
		if (pPtr == itemPtr)
			return false;
	}

	return dObj != item && (itemPtr->containmentSet() & ProtoObj::kIsTangible);
}

bool PhysicalContainerProto::canContainAt(ObjectID dObj, ObjectID item, const TilePoint &where) {
	if (canContain(dObj, item) == false)
		return false;
	return true;
}

bool PhysicalContainerProto::useAction(ObjectID dObj, ObjectID enactor) {
	bool result;
	GameObject *dObjPtr = GameObject::objectAddress(dObj);

	if (dObjPtr->_data.objectFlags & kObjectOpen)
		result = close(dObj, enactor);
	else
		result = open(dObj, enactor);

	return result;
}

//  Determine if this object can be opened
bool PhysicalContainerProto::canOpen(ObjectID dObj, ObjectID) {
	GameObject *dObjPtr = GameObject::objectAddress(dObj);

	return !dObjPtr->isLocked() && !dObjPtr->isOpen();
}

//  Open a physical container
bool PhysicalContainerProto::openAction(ObjectID dObj, ObjectID) {
	ContainerNode *cn;

	GameObject *dObjPtr = GameObject::objectAddress(dObj);

	assert(!dObjPtr->isOpen() && !dObjPtr->isLocked());

	cn = CreateContainerNode(dObj, false);
	cn->markForShow();						   //  Deferred open
	dObjPtr->_data.objectFlags |= kObjectOpen; //  Set open bit;
	g_vm->_cnm->setUpdate(dObjPtr->IDParent());

	return true;
}

bool PhysicalContainerProto::closeAction(ObjectID dObj, ObjectID) {
	GameObject *dObjPtr = GameObject::objectAddress(dObj);
	ContainerNode *cn = g_vm->_cnm->find(dObj, ContainerNode::kPhysicalType);

	assert(dObjPtr->isOpen());
	assert(cn);

	//  Delete the container (lazy delete)
	cn->markForDelete();

	//  Clear open bit
	dObjPtr->_data.objectFlags &= ~kObjectOpen;
	g_vm->_cnm->setUpdate(dObjPtr->IDParent());

	return true;
}

//  Determine if this object's lock can be toggled
bool PhysicalContainerProto::canToggleLock(ObjectID dObj, ObjectID enactor, uint8 keyCode) {
	GameObject *dObjPtr = GameObject::objectAddress(dObj);

	return keyCode == lockType && !dObjPtr->isOpen();
}

//  Unlock or lock the physical container
bool PhysicalContainerProto::acceptLockToggleAction(ObjectID dObj, ObjectID enactor, uint8) {
	GameObject *dObjPtr = GameObject::objectAddress(dObj);

	//  Toggle locked bit
	dObjPtr->_data.objectFlags ^= kObjectLocked;

	return true;
}

//  Insert another object into this object
bool PhysicalContainerProto::acceptInsertionAction(ObjectID dObj, ObjectID enactor, ObjectID item,
												   int16 num) {
	assert(isObject(dObj));
	assert(isObject(item));

	GameObject *dObjPtr = GameObject::objectAddress(dObj);
	GameObject *itemPtr = GameObject::objectAddress(item);

	//  Place the object in the container (if possible)
	if ((dObjPtr->_data.objectFlags & kObjectLocked) ||
		!dObjPtr->placeObject(enactor, item, true, num)) {
		if (isWorld(dObjPtr->IDParent()))
			dObjPtr->dropInventoryObject(itemPtr, num);
		else {
			if (!itemPtr->dropOn(enactor, dObjPtr->IDParent(), num))
				return false;
		}
	}

	return true;
}

//  Insert another object into this object at the specified slot
bool PhysicalContainerProto::acceptInsertionAtAction(ObjectID dObj, ObjectID, ObjectID item,
													 const TilePoint &where, int16 num) {
	assert(isObject(dObj));
	assert(isObject(item));

	GameObject *dObjPtr = GameObject::objectAddress(dObj);
	GameObject *itemPtr = GameObject::objectAddress(item);
	GameObject *extractedObj = nullptr;
	Location oldLoc(itemPtr->getLocation(), itemPtr->IDParent());

	//  Split the merged object if needed.
	if (itemPtr->isMergeable()			//  If mergeable
		&& num < itemPtr->getExtra()) { //  And not dropping whole pile
		if (num == 0)
			return false; //  If mergeing zero, then do nothing

		extractedObj = itemPtr->extractMerged(itemPtr->getExtra() - num);
		if (extractedObj == nullptr)
			return false;

		extractedObj->move(oldLoc);
	}

	itemPtr->move(Location(0, 0, 0, ImportantLimbo));
	if (dObjPtr->canFitBulkwise(itemPtr) && dObjPtr->canFitMasswise(itemPtr)) {
		itemPtr->move(Location(where, dObj));
		return true;
	}
	itemPtr->move(oldLoc);
	if (extractedObj != nullptr)
		GameObject::mergeWith(extractedObj, itemPtr, extractedObj->getExtra());

	return false;
}

// ------------------------------------------------------------------------
//	Determine if the specified object can fit within the specified container
//	based upon bulk

bool PhysicalContainerProto::canFitBulkwise(GameObject *container, GameObject *obj) {
#if DEBUG
	if (massAndBulkCount)
#endif
	{
		uint16 maxBulk = container->bulkCapacity();
		uint16 totalBulk = container->totalContainedBulk();

		return totalBulk + obj->totalBulk() <= maxBulk;
	}

#if DEBUG
	return true;
#endif
}

// ------------------------------------------------------------------------
//	Determine if the specified object can fit within the specified container
//	based upon mass

bool PhysicalContainerProto::canFitMasswise(GameObject *container, GameObject *obj) {
#if DEBUG
	if (massAndBulkCount)
#endif
	{
		if (!isWorld(container->IDParent()))
			return container->parent()->canFitMasswise(obj);

		return true;
	}

#if DEBUG
	return true;
#endif
}

// ------------------------------------------------------------------------
//	Return the maximum mass capacity for the specified container

uint16 PhysicalContainerProto::massCapacity(GameObject *container) {
	if (!isWorld(container->IDParent()))
		return container->parent()->massCapacity();

	return unlimitedCapacity;
}

// ------------------------------------------------------------------------
//	Return the maximum bulk capacity for the specified container

uint16 PhysicalContainerProto::bulkCapacity(GameObject *) { return bulk * 4; }

/* ==================================================================== *
   KeyProto class
 * ==================================================================== */

//  Put key into mouse with intention to use
} // namespace Saga2
