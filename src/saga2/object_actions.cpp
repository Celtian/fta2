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

//  generic actions

//  Simple use command
bool ProtoObj::use(ObjectID dObj, ObjectID enactor) {
	assert(dObj != Nothing);

	int16 scriptResult;

	//  Setup use cursor, if necessary
	if (setUseCursor(dObj))
		return true;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onUse, dObj, enactor, Nothing)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return useAction(dObj, enactor);
}

//  The default action is not to set up a use cursor
bool ProtoObj::setUseCursor(ObjectID dObj) { return false; }

//  The virtual use action command
bool ProtoObj::useAction(ObjectID dObj, ObjectID enactor) { return false; }

//  UseOn object command
bool ProtoObj::useOn(ObjectID dObj, ObjectID enactor, ObjectID item) {
	assert(dObj != Nothing);
	assert(item != Nothing);

	int16 scriptResult;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onUseOn, dObj, enactor, item)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	//  If script has not aborted action call virtual useOnAction
	//  function
	return useOnAction(dObj, enactor, item);
}

//  Perform the use on action
bool ProtoObj::useOnAction(ObjectID dObj, ObjectID enactor, ObjectID item) { return false; }

//  UseOn active item command
bool ProtoObj::useOn(ObjectID dObj, ObjectID enactor, ActiveItem *item) {
	assert(dObj != Nothing);
	assert(item != nullptr);

	int16 scrResult;

	scriptCallFrame scf;
	scriptResult sResult;

	scf.invokedObject = dObj;
	scf.enactor = enactor;
	scf.directObject = dObj;
	scf.indirectTAI = item->thisID();
	scf.value = 0;

	//  Call the SAGA script, if there is one.
	sResult = runObjectMethod(dObj, Method_GameObject_onUseOnTAI, scf);

	//  If the script actually ran, and it didn't return a code
	//  telling us to abort the action...
	if (sResult == kScriptResultFinished)
		scrResult = scf.returnVal;
	else
		scrResult = kActionResultNotDone;
	if (scrResult != kActionResultNotDone)
		return scrResult == kActionResultSuccess;

	return useOnAction(dObj, enactor, item);
}

//  Perform the use on action
bool ProtoObj::useOnAction(ObjectID dObj, ObjectID enactor, ActiveItem *item) { return false; }

//  UseOn location command
bool ProtoObj::useOn(ObjectID dObj, ObjectID enactor, const Location &loc) {
	assert(dObj != Nothing);
	assert(loc != Nowhere && loc._context != Nothing);

	/*  int16   scrResult;

		scriptCallFrame scf;
		scriptResult    sResult=(scriptResult) kActionResultNotDone;

		scf.invokedObject   = dObj;
		scf.enactor         = enactor;
		scf.directObject    = dObj;
		//scf.indirectTAI       = item->thisID();
	//  scf.indirectObject  = indirectObj;
		scf.value           = 0;

			//  Call the SAGA script, if there is one.
	//  sResult = runObjectMethod( dObj, Method_GameObject_onUseOnTAI, scf );

			//  If the script actually ran, and it didn't return a code
			//  telling us to abort the action...
		if ( sResult == kScriptResultFinished )
			scrResult=scf.returnVal;
		else
			scrResult=kActionResultNotDone;
	*/
	/*
	  //  Handle object script in a standard fashion
  if (    ( scriptResult =    stdActionScript(
								  Method_GameObject_useOnTAI,
								  dObj, enactor, item->thisID() ) )
			  !=  kActionResultNotDone )
	  return scriptResult == kActionResultSuccess;

	  //  If script has not aborted action call virtual useOnAction
	  //  function
*/ /*
	 if ( scrResult != kActionResultNotDone )
		 return scrResult == kActionResultSuccess;
 */
	return useOnAction(dObj, enactor, loc);
}

//  Perform the use on action
bool ProtoObj::useOnAction(ObjectID dObj, ObjectID enactor, const Location &loc) { return false; }

//-----------------------------------------------------------------------
//	Returns true if object in continuous use.

bool ProtoObj::isObjectBeingUsed(GameObject *) { return false; }

//-----------------------------------------------------------------------
//	Determine if the specified object's 'use' slot is available within the
//	specified actor

bool ProtoObj::useSlotAvailable(GameObject *, Actor *) { return false; }

//  Open this object
bool ProtoObj::open(ObjectID dObj, ObjectID enactor) {
	assert(dObj != Nothing);

	int16 scriptResult;

	if (!canOpen(dObj, enactor))
		return false;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onOpen, dObj, enactor, Nothing)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return openAction(dObj, enactor);
}

//  Virtual function to determine if this object can be opened
bool ProtoObj::canOpen(ObjectID, ObjectID) { return false; }

//  Virtual function to actually open the object
bool ProtoObj::openAction(ObjectID, ObjectID) { return false; }

//  Close this object
bool ProtoObj::close(ObjectID dObj, ObjectID enactor) {
	assert(dObj != Nothing);

	int16 scriptResult;
	GameObject *dObjPtr = GameObject::objectAddress(dObj);

	if (!dObjPtr->isOpen())
		return false;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onClose, dObj, enactor, Nothing)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return closeAction(dObj, enactor);
}

//  Virtual function to actually close the object
bool ProtoObj::closeAction(ObjectID, ObjectID) { return false; }

//  Take this object
bool ProtoObj::take(ObjectID dObj, ObjectID enactor, int16 num) {
	assert(dObj != Nothing);
	assert(g_vm->_mouseInfo->getObjectId() == Nothing);

	// >>> this needs to be dynamic!
	if (mass > 200 || bulk > 200)
		return false;

	int16 scriptResult;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onTake, dObj, enactor, Nothing)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return takeAction(dObj, enactor, num);
}

//  Virtual function to take the object
bool ProtoObj::takeAction(ObjectID, ObjectID) { return false; }

//  Virtual function to take the object
bool ProtoObj::takeAction(ObjectID, ObjectID, int16 num) { return false; }

//  Drop this object at the specified location
bool ProtoObj::drop(ObjectID dObj, ObjectID enactor, const Location &loc, int16 num) {
	assert(dObj != Nothing);

	if (!canDropAt(dObj, enactor, loc))
		return false;

	//  Handle object script in a non-standard fashion
	scriptCallFrame scf;
	scriptResult sResult;

	scf.invokedObject = dObj;
	scf.enactor = enactor;
	scf.directObject = dObj;
	scf.indirectObject = loc._context;
	scf.coords = loc;
	scf.value = 0;

	//  Call the SAGA script, if there is one.
	sResult = runObjectMethod(dObj, Method_GameObject_onDrop, scf);

	//  If the script actually ran, and it didn't return a code
	//  telling us to abort the action...
	if (sResult == kScriptResultFinished && scf.returnVal != kActionResultNotDone)
		return scf.returnVal == kActionResultSuccess;

	return dropAction(dObj, enactor, loc, num);
}

//  Virtual function to determine if this object can be dropped at the
//  specified location
bool ProtoObj::canDropAt(ObjectID, ObjectID, const Location &) { return false; }

//  Virtual function to drop the object
bool ProtoObj::dropAction(ObjectID, ObjectID, const Location &, int16) { return false; }

//  drop an object onto another object and handle the result.
bool ProtoObj::dropOn(ObjectID dObj, ObjectID enactor, ObjectID target, int16 count) {
	assert(dObj != Nothing);

	// this prevents objects from being dropped on themselves
	if (target == dObj)
		return true;

	int16 scriptResult;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onDropOn, dObj, enactor, target,
										count)) != kActionResultNotDone) {
		return scriptResult == kActionResultSuccess;
	}

	//  At this point we should probably _split_ the object...

	return dropOnAction(dObj, enactor, target, count);
}

//  Do the actual drop
bool ProtoObj::dropOnAction(ObjectID dObj, ObjectID enactor, ObjectID target, int count) {
	ProtoObj *targetProto = GameObject::protoAddress(target);

	//  For now, we just re-send the drop message to the object
	//  being dropped on...

	return targetProto->acceptDrop(target, enactor, dObj, count);
}

//  drop this object onto a TAG
bool ProtoObj::dropOn(ObjectID dObj, ObjectID enactor, ActiveItem *target, const Location &loc,
					  int16 num) {
	assert(dObj != Nothing);
	assert(target != nullptr);
	assert(isWorld(loc._context));

	return dropOnAction(dObj, enactor, target, loc, num);
}

//  Virtual function to drop an object on a TAG
bool ProtoObj::dropOnAction(ObjectID, ObjectID, ActiveItem *, const Location &, int16) {
	return false;
}

//  Strike another object with this object
bool ProtoObj::strike(ObjectID dObj, ObjectID enactor, ObjectID item) {
	assert(isObject(dObj) || isActor(dObj));
	assert(isObject(item) || isActor(item));

	int16 scriptResult;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onStrike, dObj, enactor, item)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return strikeAction(dObj, enactor, item);
}

//  Virtual function to strike another object with this object
bool ProtoObj::strikeAction(ObjectID, ObjectID, ObjectID) { return false; }

//  Damage another object with this object
bool ProtoObj::damage(ObjectID dObj, ObjectID enactor, ObjectID target) {
	assert(isObject(dObj) || isActor(dObj));
	assert(isObject(target) || isActor(target));

	int16 scriptResult;

	if ((scriptResult = stdActionScript(Method_GameObject_onDamage, dObj, enactor, target)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return damageAction(dObj, enactor, target);
}

//  Virtual function to damage another object with this object
bool ProtoObj::damageAction(ObjectID, ObjectID, ObjectID) { return false; }

//  Eat this object
bool ProtoObj::eat(ObjectID dObj, ObjectID enactor) {
	assert(dObj != Nothing);

	int16 scriptResult;

	//  Handle object script in a standard fashion
	warning("ProtoObj::eat: Method_GameObject_onEat undefined");
	if ((scriptResult = stdActionScript(Method_GameObject_onEat, dObj, enactor, Nothing)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return eatAction(dObj, enactor);
}

//  Virtual function to eat this object
bool ProtoObj::eatAction(ObjectID, ObjectID) { return false; }

//  Insert this object into another object
bool ProtoObj::insert(ObjectID dObj, ObjectID enactor, ObjectID item) {
	assert(dObj != Nothing);
	assert(item != Nothing);

	int16 scriptResult;

	//  Handle object script in a standard fashion
	warning("ProtoObj::insert: Method_GameObject_onInsert undefined");
	if ((scriptResult = stdActionScript(Method_GameObject_onInsert, dObj, enactor, item)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return insertAction(dObj, enactor, item);
}

//  Virtual function to insert this object into another object
bool ProtoObj::insertAction(ObjectID, ObjectID, ObjectID) { return false; }

//  Remove this object from the object it is in
bool ProtoObj::remove(ObjectID dObj, ObjectID enactor) {
	assert(dObj != Nothing);

	int16 scriptResult;

	//  Handle object script in a standard fashion
	warning("ProtoObj::remove: Method_GameObject_onRemove undefined");
	if ((scriptResult = stdActionScript(Method_GameObject_onRemove, dObj, enactor, Nothing)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return removeAction(dObj, enactor);
}

//  Virtual function to remove this object from the object it is in
bool ProtoObj::removeAction(ObjectID, ObjectID) { return false; }

//  Handle the effects of an object being dropped on this object
bool ProtoObj::acceptDrop(ObjectID dObj, ObjectID enactor, ObjectID droppedObj, int count) {
	assert(dObj != Nothing);
	assert(droppedObj != Nothing);

	int16 scriptResult;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onAcceptDrop, dObj, enactor, droppedObj,
										count)) != kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return acceptDropAction(dObj, enactor, droppedObj, count);
}

//  Virtual function to handle the effects of an object being dropped
//  on this object
bool ProtoObj::acceptDropAction(ObjectID dObj, ObjectID enactor, ObjectID droppedObj, int count) {
	return acceptInsertion(dObj, enactor, droppedObj, count);
}

bool ProtoObj::acceptDamage(ObjectID dObj, ObjectID enactor, int8 absDamage,
							effectDamageTypes dType, int8 dice, uint8 sides, int8 perDieMod) {
	int16 scriptResult;

	if ((scriptResult = stdActionScript(Method_GameObject_onAcceptDamage, dObj, enactor,
										Nothing)) != kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return acceptDamageAction(dObj, enactor, absDamage, dType, dice, sides, perDieMod);
}

//  Virtual function to damage this object directly
bool ProtoObj::acceptDamageAction(ObjectID, ObjectID, int8, effectDamageTypes, int8, uint8, int8) {
	return true;
}

bool ProtoObj::acceptHealing(ObjectID dObj, ObjectID enactor, int8 absDamage, int8 dice,
							 uint8 sides, int8 perDieMod) {
	int8 pdm = perDieMod;
	int16 damage = 0;
	assert(dObj != Nothing);
	damage = absDamage;
	if (dice)
		for (int d = 0; d < ABS(dice); d++)
			damage += (g_vm->_rnd->getRandomNumber(sides - 1) + pdm + 1) * (dice > 0 ? 1 : -1);

	return acceptHealingAction(dObj, enactor, damage);
}

//  Virtual function to damage this object directly
bool ProtoObj::acceptHealingAction(ObjectID, ObjectID, int8) { return false; }

//  Accept strike from another object (allows this object to cause
//  damage to the striking object).
bool ProtoObj::acceptStrike(ObjectID dObj, ObjectID enactor, ObjectID strikingObj,
							uint8 skillIndex) {
	assert(dObj != Nothing);
	assert(strikingObj != Nothing);

	int16 scriptResult;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onAcceptStrike, dObj, enactor,
										strikingObj)) != kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return acceptStrikeAction(dObj, enactor, strikingObj, skillIndex);
}

//  Virtual function to handle the effects of a strike on this object
bool ProtoObj::acceptStrikeAction(ObjectID, ObjectID, ObjectID, uint8) { return true; }

//  Unlock or lock this object with a key.
bool ProtoObj::acceptLockToggle(ObjectID dObj, ObjectID enactor, uint8 keyCode) {
	assert(dObj != Nothing);

	int16 scriptResult;

	if (!canToggleLock(dObj, enactor, keyCode))
		return false;

	//  Handle object script in a standard fashion
	warning("ProtoObj::acceptLockToggle: Method_GameObject_onAcceptLockToggle undefined");
	if ((scriptResult = stdActionScript(Method_GameObject_onAcceptLockToggle, dObj, enactor,
										Nothing)) != kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return acceptLockToggleAction(dObj, enactor, keyCode);
}

//  Virtual function to determine if the lock can be toggled
bool ProtoObj::canToggleLock(ObjectID, ObjectID, uint8) { return false; }

//  Virtual function to actually toggle the lock
bool ProtoObj::acceptLockToggleAction(ObjectID, ObjectID, uint8) { return false; }

//  Mix this object with another.
bool ProtoObj::acceptMix(ObjectID dObj, ObjectID enactor, ObjectID mixObj) {
	assert(dObj != Nothing);
	assert(mixObj != Nothing);

	int16 scriptResult;

	//  Handle object script in a standard fashion
	warning("ProtoObj::acceptMix: Method_GameObject_onAcceptMix undefined");
	if ((scriptResult = stdActionScript(Method_GameObject_onAcceptMix, dObj, enactor, mixObj)) !=
		kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return acceptMixAction(dObj, enactor, mixObj);
}

//  Virtual function to mix this object with another
bool ProtoObj::acceptMixAction(ObjectID, ObjectID, ObjectID) { return false; }

//  Insert another object into this object.
bool ProtoObj::acceptInsertion(ObjectID dObj, ObjectID enactor, ObjectID item, int16 count) {
	assert(dObj != Nothing);
	assert(item != Nothing);

	if (!canContain(dObj, item))
		return false;

	int16 scriptResult;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onAcceptInsertion, dObj, enactor, item,
										count)) != kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return acceptInsertionAction(dObj, enactor, item, count);
}

//  Virtual function to insert an object into this object
bool ProtoObj::acceptInsertionAction(ObjectID, ObjectID, ObjectID, int16) { return false; }

//  Insert another object into this object at a specified slot
bool ProtoObj::acceptInsertionAt(ObjectID dObj, ObjectID enactor, ObjectID item,
								 const TilePoint &where, int16 num) {
	assert(dObj != Nothing);
	assert(item != Nothing);

	if (!canContainAt(dObj, item, where))
		return false;

	int16 scriptResult;

	//  Handle object script in a standard fashion
	if ((scriptResult = stdActionScript(Method_GameObject_onAcceptInsertion, dObj, enactor,
										item)) != kActionResultNotDone)
		return scriptResult == kActionResultSuccess;

	return acceptInsertionAtAction(dObj, enactor, item, where, num);
}

//  Virtual function to insert another object into this object at a
//  specified slot
bool ProtoObj::acceptInsertionAtAction(ObjectID, ObjectID, ObjectID, const TilePoint &, int16) {
	return false;
}

} // namespace Saga2
