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

#include "platform/runtime.h"

#include "saga2/saga2.h"
#include "saga2/fta.h"
#include "saga2/script.h"
#include "saga2/script_objects.h"
#include "saga2/script_actor.h"
#include "saga2/actor.h"
#include "saga2/speech.h"
#include "saga2/assign.h"
#include "saga2/intrface.h"
#include "saga2/document.h"
#include "saga2/motion.h"
#include "saga2/sensor.h"
#include "saga2/magic.h"
#include "saga2/uidialog.h"
#include "saga2/mission.h"
#include "saga2/band.h"
#include "saga2/tromode.h"
#include "saga2/automap.h"
#include "saga2/videobox.h"
#include "saga2/display.h"
#include "saga2/transit.h"
#include "saga2/contain.h"
#include "saga2/tile.h"
#include "saga2/tilemode.h"

void drawMainDisplay();

#define MONOLOG(s)                                                                                 \
	{                                                                                              \
		debugC(2, kDebugScripts, "cfunc: " #s);                                                    \
	}
#define OBJLOG(s)                                                                                  \
	{                                                                                              \
		debugC(2, kDebugScripts, "cfunc: [%s]." #s,                                                \
			   (((ObjectData *)thisThread->_thisObject)->obj)->originalName());                    \
	}

namespace Saga2 {

extern WorldMapData *mapList; //  master map data array

//-----------------------------------------------------------------------
//	Recharges this object
//		void "c" recharge( void );

int16 scriptGameObjectThisID(int16 *args) {
	OBJLOG(ThisID);
	GameObject      *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->thisID();
}

int16 scriptGameObjectRecharge(int16 *args) {
	OBJLOG(Recharge);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	obj->recharge();
	return 0;
}

//-----------------------------------------------------------------------
//	this returns the type of charge this item should have
//  none, red, violet, etc...
//		int "c" getChargeType( void );

int16 scriptGameObjectGetChargeType(int16 *args) {
	OBJLOG(GetChargeType);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->getChargeType();
}

//-----------------------------------------------------------------------
//	Move an object to a new location. (optional 4th parameter
//	is for actor facing, only used by actors)
//		void "c" move( int u, int v, int z, ... );

int16 scriptActorMove(int16 *args) {
	OBJLOG(Move);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	//  Move the object to a new location
	obj->move(TilePoint(args[0], args[1], args[2]));

	//  If optional 4th parameter is present, then set actor facing
	if (thisThread->_argCount > 3 && isActor(obj)) {
		Actor *a = (Actor *)obj;

		a->_currentFacing = args[3];
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Move object relative to another object (optional 4th
//	parameter is for actor facing, only used by actors)
//		void "c" moveRel( GameObject id baseObj, int angle, int distance, ... );

extern const StaticTilePoint dirTable[8];

int16 scriptActorMoveRel(int16 *args) {
	OBJLOG(MoveRel);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj,
			   *baseObj = GameObject::objectAddress(args[0]);
	Location l;
	TilePoint tp;

	l._context = baseObj->IDParent();
	tp = baseObj->getLocation();

	//  Add offset for angle and distance
	tp += (dirTable[args[1] & 7] * args[2]) / 3;

	//  Move the object to a new location
	*(TilePoint *)&l = tp;
	obj->move(l);

	//  If optional 4th parameter is present, then set actor facing
	if (thisThread->_argCount > 3 && isActor(obj)) {
		Actor *a = (Actor *)obj;

		a->_currentFacing = args[3];
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Transfer object to a new context. (optional 4th parameter
//	is for actor facing, only used by actors)
//		void "c" transfer( GameObject id context, int u, int v, int z, ... );

int16 scriptActorTransfer(int16 *args) {
	OBJLOG(Transfer);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	//  Move the object to a new location
	if ((isObject(args[0]) &&
		 (GameObject::protoAddress(args[0])->containmentSet() & ProtoObj::kIsContainer)) ||
		isActor(args[0])) {
		ObjectID targetID = args[0];
		GameObject *target = GameObject::objectAddress(targetID);
		TilePoint targetSlot;

		//  If it's an actor we're moving to, then "place" the object rather than
		//  using the explicit coordinates specified
		if (target->getAvailableSlot(obj, &targetSlot)) {
			uint16 cSet = target->proto()->containmentSet();

			obj->move(Location(targetSlot, targetID));
			if ((cSet & (ProtoObj::kIsIntangible | ProtoObj::kIsContainer)) ==
				(ProtoObj::kIsIntangible | ProtoObj::kIsContainer))
				g_vm->_cnm->setUpdate(targetID);
		}
	} else {
		obj->move(Location(args[1], args[2], args[3], args[0]));
	}

	//  If optional 5th parameter is present, then set actor facing
	if (thisThread->_argCount > 4 && isActor(obj)) {
		Actor *a = (Actor *)obj;

		a->_currentFacing = args[4];
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Pick a random location for an object within an area
//		void "c" moveRandom( int u, int v, int z, int distance );

int16 scriptMoveRandom(int16 *args) {
	OBJLOG(MoveRandom);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	TilePoint tpMin, tpMax;
	int16 distance = args[3];

	tpMin.u = args[0] - distance;
	tpMin.v = args[1] - distance;
	tpMin.z = 0;

	tpMax.u = args[0] + distance;
	tpMax.v = args[1] + distance;
	tpMax.z = 100;

	obj->moveRandom(tpMin, tpMax);
	return 0;
}

//-----------------------------------------------------------------------
//	Return Name ID of actor
//		int "c" name( void );

int16 scriptActorGetName(int16 *) {
	OBJLOG(GetName);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	int16 oldName = obj->getNameIndex();

	return oldName;
}

//-----------------------------------------------------------------------
//	Set Name ID of actor
//		int "c" setName( int nameID );

int16 scriptActorSetName(int16 *args) {
	OBJLOG(SetName);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	int16 oldName = obj->getNameIndex();

	obj->setNameIndex(args[0]);

	return oldName;
}

//-----------------------------------------------------------------------
//	return current object prototype
//		int "c" proto( void );

int16 scriptActorGetProto(int16 *) {
	OBJLOG(GetProto);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	return obj->getProtoNum();
}

//-----------------------------------------------------------------------
// Set object prototype and return old proto
//		int "c" setProto( int protoID );

int16 scriptActorSetProto(int16 *args) {
	OBJLOG(SetProto);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	int16 oldProto = obj->getProtoNum();

	if (isActor(obj) && (((Actor *)obj)->_flags & Actor::kAFTemporary)) {
		decTempActorCount(oldProto);
		incTempActorCount(args[0]);
	}

	obj->setProtoNum(args[0]);

	return oldProto;
}

//-----------------------------------------------------------------------
//	return current object prototype class
//		int "c" protoClass( void );

int16 scriptActorGetProtoClass(int16 *) {
	OBJLOG(GetProtoClass);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	ProtoObj *objProto = obj->proto();

	return objProto->classType;
}

//-----------------------------------------------------------------------
//	return current object prototype
//		int "c" getScript( void );

int16 scriptActorGetScript(int16 *) {
	OBJLOG(GetScript);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	return obj->getScript();
}

//-----------------------------------------------------------------------
// Set object script index and return old script
//		int "c" setScript( int protoID );

int16 scriptActorSetScript(int16 *args) {
	OBJLOG(SetScript);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	int16 oldScript = obj->getScript();

	obj->setScript(args[0]);

	return oldScript;
}

//-----------------------------------------------------------------------
//	Use this object
//		int "c" use( GameObject id enactor );

int16 scriptGameObjectUse(int16 *args) {
	OBJLOG(Use);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->use(args[0]);
}

//-----------------------------------------------------------------------
//	Use this object on another object
//		int "c" useOn( GameObject id enactor, GameObject id target );

int16 scriptGameObjectUseOn(int16 *args) {
	OBJLOG(UseOn);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->useOn(args[0], args[1]);
}

//-----------------------------------------------------------------------
//	Use this object on a TAI
//		int "c" useOnTAI( GameObject id enactor, TileActivityInstance id target );

int16 scriptGameObjectUseOnTAI(int16 *args) {
	OBJLOG(UseOnTAI);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->useOn(args[0], ActiveItem::activeItemAddress(args[1]));
}

//-----------------------------------------------------------------------
//	Drop this object
//		int "c" drop(
//			GameObject id  enactor,
//			GameObject id  context,
//			int                u,
//			int                v,
//			int                z );

int16 scriptGameObjectDrop(int16 *args) {
	OBJLOG(Drop);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->drop(args[0], Location(args[2], args[3], args[4], args[1]));
}

//-----------------------------------------------------------------------
//	Drop this object on another object
//		int "c" dropOn( GameObject id enactor, GameObject id target );

int16 scriptGameObjectDropOn(int16 *args) {
	OBJLOG(DropOn);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->dropOn(args[0], args[1]);
}

//-----------------------------------------------------------------------
//	Drop this object on another object.  For mergeable objects only
//		int "c" dropMergeableOn(
//			GameObject id  enactor,
//			GameObject id  target,
//			int                count );

int16 scriptGameObjectDropMergeableOn(int16 *args) {
	OBJLOG(DropMergeableOn);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->dropOn(args[0], args[1], args[2]);
}

//-----------------------------------------------------------------------
//	Drop this object on a TAI
//		int "c" dropOnTAI(
//			GameObject id          enactor,
//			TileActivityInstance id target,
//			GameObject id          context,
//			int                        u,
//			int                        v,
//			int                        z );

int16 scriptGameObjectDropOnTAI(int16 *args) {
	OBJLOG(DropOnTAI);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->dropOn(args[0], ActiveItem::activeItemAddress(args[1]),
					   Location(args[3], args[4], args[5], args[2]));
}

//-----------------------------------------------------------------------
//	Causes actor (or object) to speak...
//		void "c" say( int flags, int sampleID, string, ... );

static Speech *findActorSpeech(GameObject *obj, uint16 flags) {
	Speech *sp;
	sp = speechList.findSpeech(obj->thisID());
	if (sp == nullptr) {
		uint16 spFlags = 0;

		if (flags & kSpeakNoAnimate)
			spFlags |= Speech::kSpNoAnimate;
		if (flags & kSpeakLock)
			spFlags |= Speech::kSpLock;

		sp = speechList.newTask(obj->thisID(), spFlags);

		if (sp == nullptr)
			return nullptr;
	}

	return sp;
}

int16 scriptActorSay(int16 *args) {
	OBJLOG(Say);
	//  Actor speech enums -- move these to include file
	// MOVED TO SPEECH.H - EO
	//	enum {
	//		kSpeakContinued  = (1<<0),           // Append next speech
	//		kSpeakNoAnimate  = (1<<1),           // Don't animate speaking
	//		kSpeakWait       = (1<<2),           // wait until speech finished
	//		kSpeakLock       = (1<<3),           // LockUI while speaking
	//	};

	//  'obj' is the actor doing the speaking.
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	uint16 flags = args[0];
	Speech *sp;

	if (isActor(obj)) {
		Actor *a = (Actor *)obj;

		if (a->isDead())
			return 0;
	}

	//  Determine if a speech record is being built for this actor.
	//  If so, then retrieve it. If not, then build a new one and
	//  retrieve it.
	sp = findActorSpeech(obj, flags);
	if (sp == nullptr)
		return 0;

	//  Loop through each of the arguments.
	//  REM: Might want to do some range checking on the arguments.
	for (int i = 1; i < thisThread->_argCount; i += 2) {
		uint16 sampleNum = args[i];
		char *speechText = STRING(args[i + 1]);

		debugC(2, kDebugScripts, "Speech Text: - %s", speechText);
		sp->append(speechText, sampleNum,
				   thisThread->displayString(args[i + 1], sp->textLanguage()));
	}

	//  If we're ready to activate the speech
	if (flags & kSpeakContinued)
		return 0;
	//  If we're going to wait for it synchronously
	if (flags & kSpeakWait) {
		thisThread->waitForEvent(Thread::kWaitOther, nullptr);
		sp->setWakeUp(getThreadID(thisThread));
	}

	//  Move speech to active queue
	sp->activate();

	return 0;
}

//-----------------------------------------------------------------------
//	Appends a string of text (no samples) to speech buffer, but does not
//	begin the speech
//		void "c" sayText( string txt, ... );

int16 scriptActorSayText(int16 *args) {
	OBJLOG(SayText);
	//  'obj' is the actor doing the speaking.
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	Speech *sp;
	char buffer[256];

	//  Determine if a speech record is being built for this actor.
	//  If so, then retrieve it. If not, then fail.
	sp = speechList.findSpeech(obj->thisID());
	if (sp == nullptr)
		return 0;

	stringf(buffer, sizeof buffer, args[0], &args[1]);
	char translated[512];
	stringf(translated, sizeof translated, args[0], &args[1], sp->textLanguage());
	sp->append(buffer, 0, translated);
	return 1;
}

//-----------------------------------------------------------------------
//	Returns overall type of object
//		int "c" objectType( void );

int16 scriptActorObjectType(int16 *) {
	OBJLOG(ObjectType);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return (int16)(obj->containmentSet());
}

//-----------------------------------------------------------------------
//	Returns overall type of object
//		GameObject id "c" copyObject( void );

int16 scriptActorCopyObject(int16 *) {
	OBJLOG(CopyObject);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	Location l(0, 0, 0, Nothing);

	return (int16)(obj->copy(l));
}

//-----------------------------------------------------------------------
//	Determine if this object is activated
//		int "c" isActivated( void );

int16 scriptGameObjectIsActivated(int16 *args) {
	OBJLOG(IsActivated);
	return (((ObjectData *)thisThread->_thisObject)->obj)->isActivated();
}

//-----------------------------------------------------------------------
//	Object flags access functions

int16 scriptActorGetOpen(int16 *) {
	OBJLOG(GetOpen);
	return (((ObjectData *)thisThread->_thisObject)->obj)->isOpen();
}

int16 scriptActorGetLocked(int16 *) {
	OBJLOG(GetLocked);
	return (((ObjectData *)thisThread->_thisObject)->obj)->isLocked();
}

int16 scriptActorGetImportant(int16 *) {
	OBJLOG(GetImportant);
	return (((ObjectData *)thisThread->_thisObject)->obj)->isImportant();
}

int16 scriptActorGetScavengable(int16 *) {
	OBJLOG(GetScavengable);
	return (((ObjectData *)thisThread->_thisObject)->obj)->isScavengable();
}

/*
int16 scriptActorSetOpen( int16 *args )
{
	(((ObjectData *)thisThread->_thisObject)->obj)->setFlags(
		args[0] ? 0xffff : 0,
		kObjectOpen );
	return 0;
}

int16 scriptActorSetLocked( int16 *args )
{
	(((ObjectData *)thisThread->_thisObject)->obj)->setFlags(
		args[0] ? 0xffff : 0,
		kObjectLocked );
	return 0;
}
*/

int16 scriptActorSetImportant(int16 *args) {
	OBJLOG(SetImportant);
	(((ObjectData *)thisThread->_thisObject)->obj)
		->setFlags(args[0] ? (int16)0xffff : (int16)0, kObjectImportant);
	return 0;
}

int16 scriptActorSetScavengable(int16 *args) {
	OBJLOG(SetScavengable);
	(((ObjectData *)thisThread->_thisObject)->obj)
		->setFlags(args[0] ? (int16)0xffff : (int16)0, kObjectScavengable);
	return 0;
}

//-----------------------------------------------------------------------
//	Create a new timer for this object
//		int "c" addTimer( int timerID, int frameInterval );

int16 scriptGameObjectAddTimer(int16 *args) {
	OBJLOG(AddTimer);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->addTimer(args[0], args[1]);
}

//-----------------------------------------------------------------------
//	Create a new timer for this object using the standard frame
//	interval (5 frames)
//		int "c" addStdTimer( int timerID, int frameInterval );

int16 scriptGameObjectAddStdTimer(int16 *args) {
	OBJLOG(AddStdTimer);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->addTimer(args[0]);
}

//-----------------------------------------------------------------------
//	Delete a specific timer
//		void "c" removeTimer( int timerID );

int16 scriptGameObjectRemoveTimer(int16 *args) {
	OBJLOG(RemoveTimer);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	obj->removeTimer(args[0]);

	return 0;
}

//-----------------------------------------------------------------------
//	Delete all timers for this object
//		void "c" removeAllTimers( void );

int16 scriptGameObjectRemoveAllTimers(int16 *args) {
	OBJLOG(RemoveAllTimers);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	obj->removeAllTimers();

	return 0;
}

//-----------------------------------------------------------------------
//	Create a sensor for this object to detect the proximity of a
//	protagonist
//		int "c" addProtaganistSensor( int sensorID, int range );

int16 scriptGameObjectAddProtaganistSensor(int16 *args) {
	OBJLOG(AddProtaganistSensor);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->addProtaganistSensor(args[0], args[1]);
}

//-----------------------------------------------------------------------
//	Create a sensor for this object to detect the proximity of a
//	specified actor
//		int "c" addSpecificActorSensor(
//			int            sensorID,
//			int            range,
//			Actor id   actor );

int16 scriptGameObjectAddSpecificActorSensor(int16 *args) {
	OBJLOG(AddSpecificActorSensor);
	assert(isActor(args[2]));

	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->addSpecificActorSensor(args[0], args[1],
									   (Actor *)GameObject::objectAddress(args[2]));
}

//-----------------------------------------------------------------------
//	Create a sensor for this object to detect the proximity of a
//	specified object
//		int "c" addSpecificObjectSensor(
//			int                sensorID,
//			int                range,
//			GameObject id  obj );

int16 scriptGameObjectAddSpecificObjectSensor(int16 *args) {
	OBJLOG(AddSpecificObjectSensor);
	assert(isObject(args[2]) || isActor(args[2]));

	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->addSpecificObjectSensor(args[0], args[1], args[2]);
}

//-----------------------------------------------------------------------
//	Create a sensor for this object to detect the proximity of an
//	actor with a specified property
//		int "c" addActorPropertySensor(
//			int sensorID,
//			int range,
//			int actorProperty );

int16 scriptGameObjectAddActorPropertySensor(int16 *args) {
	OBJLOG(AddActorPropertySensor);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->addActorPropertySensor(args[0], args[1], args[2]);
}

//-----------------------------------------------------------------------
//	Create a sensor for this object to detect the proximity of an
//	object with a specified property
//		int "c" addObjectPropertySensor(
//			int sensorID,
//			int range,
//			int objectProperty );

int16 scriptGameObjectAddObjectPropertySensor(int16 *args) {
	OBJLOG(AddObjectPropertySensor);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->addObjectPropertySensor(args[0], args[1], args[2]);
}

//-----------------------------------------------------------------------
//	Create a sensor for this object to detect a specified event
//	within this actor's proximity
//		int "c" addEventSensor( int sensorID, int range, int eventType );

int16 scriptGameObjectAddEventSensor(int16 *args) {
	OBJLOG(AddEventSensor);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->addEventSensor(args[0], args[1], args[2]);
}

//-----------------------------------------------------------------------
//	Delete a specified sensor
//		void "c" removeSensor( int sensorID );

int16 scriptGameObjectRemoveSensor(int16 *args) {
	OBJLOG(RemoveSensor);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	obj->removeSensor(args[0]);

	return 0;
}

//-----------------------------------------------------------------------
//	Delete every sensor for this object
//		void "c" removeAllSensors( void );

int16 scriptGameObjectRemoveAllSensors(int16 *args) {
	OBJLOG(RemoveAllSensors);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	obj->removeAllSensors();

	return 0;
}

//-----------------------------------------------------------------------
//	Determine if this object can sense the proximity of a protagonist
//		int "c" canSenseProtaganist( int range );

static int16 recordSensedObject(GameObject *obj, const SenseInfo &info, bool sensed) {
	if (!sensed)
		return false;
	scriptCallFrame &scf = thisThread->_threadArgs;
	scf.enactor = obj->thisID();
	scf.directObject = info.sensedObject->thisID();
	return true;
}

int16 scriptGameObjectCanSenseProtaganist(int16 *args) {
	OBJLOG(CanSenseProtaganist);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	SenseInfo info;

	return recordSensedObject(obj, info, obj->canSenseProtaganist(info, args[0]));
}

//-----------------------------------------------------------------------
//	Determine if this object can sense the proximity of a specific
//	actor
//		int "c" canSenseSpecificActor( int range, Actor id actor );

int16 scriptGameObjectCanSenseSpecificActor(int16 *args) {
	OBJLOG(CanSenseSpecificActor);
	assert(isActor(args[1]));

	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	SenseInfo info;

	return recordSensedObject(
		obj, info,
		obj->canSenseSpecificActor(info, args[0], (Actor *)GameObject::objectAddress(args[1])));
}

//-----------------------------------------------------------------------
//	Determine if this object can sense the proximity of a specific
//	object
//		int "c" canSenseSpecificObject( int range, GameObject id obj );

int16 scriptGameObjectCanSenseSpecificObject(int16 *args) {
	OBJLOG(CanSenseSpecificObject);
	assert(isObject(args[1]) || isActor(args[1]));

	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	SenseInfo info;

	return recordSensedObject(obj, info, obj->canSenseSpecificObject(info, args[0], args[1]));
}

//-----------------------------------------------------------------------
//	Determine if this object can sense the proximity of an actor
//	with a specified property
//		int "c" canSenseActorProperty( int range, int actorProperty );

int16 scriptGameObjectCanSenseActorProperty(int16 *args) {
	OBJLOG(CanSenseActorProperty);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	SenseInfo info;

	return recordSensedObject(obj, info, obj->canSenseActorProperty(info, args[0], args[1]));
}

//-----------------------------------------------------------------------
//	Determine if this object can sense the proximity of an object
//	with a specified property
//		int "c" canSenseObjectProperty( int range, int objectProperty );

int16 scriptGameObjectCanSenseObjectProperty(int16 *args) {
	OBJLOG(CanSenseObjectProperty);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	SenseInfo info;

	return recordSensedObject(obj, info, obj->canSenseObjectProperty(info, args[0], args[1]));
}

//-----------------------------------------------------------------------
//	returns object script, or proto's script if has none
//		int "c" getActualScript( void );

int16 scriptGameObjectGetActualScript(int16 *) {
	OBJLOG(GetActualScript);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	int16 script;

	script = obj->getScript();
	if (script == 0)
		script = obj->proto()->script;
	return script;
}

//-----------------------------------------------------------------------
//	returns the script of the prototype
//		int "c" getProtoScript( void );

int16 scriptGameObjectGetProtoScript(int16 *) {
	OBJLOG(GetProtoScript);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->proto()->script;
}

//-----------------------------------------------------------------------
//	Get and set mass count -- mergeable objects only
//		int "c" getMass( void );

int16 scriptGameObjectGetMass(int16 *) {
	OBJLOG(GetMass);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return (obj->proto()->flags & ResourceObjectPrototype::kObjPropMergeable) ? obj->getExtra() : 1;
}

//-----------------------------------------------------------------------
//	Get and set mass count -- mergeable objects only
//		int "c" setMass( int newMass );

int16 scriptGameObjectSetMass(int16 *args) {
	OBJLOG(SetMass);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	if (obj->proto()->flags & ResourceObjectPrototype::kObjPropMergeable) {
		obj->setExtra(args[0]);
		if (obj->proto()->flags & ResourceObjectPrototype::kObjPropMergeable) {
			g_vm->_cnm->setUpdate(obj->IDParent());
		}
		return true;
	} else
		return false;
}

//-----------------------------------------------------------------------
//	Get the extra scratch var
//		int "c" getExtra( void );

int16 scriptGameObjectGetExtra(int16 *) {
	OBJLOG(GetExtra);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->getExtra();
}

//-----------------------------------------------------------------------
//	Set the extra scratch var
//		void "c" setExtra( int newVal );

int16 scriptGameObjectSetExtra(int16 *args) {
	OBJLOG(SetExtra);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	obj->setExtra(args[0]);

	return 0;
}

//-----------------------------------------------------------------------
//	Make a copy of this object and all sub-objects
//		GameObject id "c" deepCopy( void );

int16 deepCopy(GameObject *src, ObjectID parentID, TilePoint tp) {
	OBJLOG(DeepCopy);
	Location l;
	int16 newID, childID;
	GameObject *childObj = nullptr;

	l.u = tp.u;
	l.v = tp.v;
	l.z = tp.z;
	l._context = parentID;

	//  Make a copy of this object, and place it in the parent container we spec'd
	newID = src->copy(l);
	if (newID == Nothing)
		return 0; //  REM: How to send error message to script?

	//  Now, recursively copy all the children of this object.
	ContainerIterator iter(src);
	while ((childID = iter.next(&childObj)))
		deepCopy(childObj, newID, childObj->getLocation());

	//  Return the ID of the object just copied.
	return newID;
}

int16 scriptGameObjectDeepCopy(int16 *args) {
	OBJLOG(DeepCopy);
	ObjectID newParentID = args[0];
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj,
			   *newParent = GameObject::objectAddress(newParentID), *newObj;
	ObjectID id;

	id = deepCopy(obj, Nothing, TilePoint(0, 0, 0));

	newObj = GameObject::objectAddress(id);
	if (newParentID != Nothing) {
		TilePoint slot;

		if (newParent->getAvailableSlot(newObj, &slot))
			newObj->move(Location(slot, newParentID));
	}

	return id;
}

//-----------------------------------------------------------------------
//	Add an enchantment to the object or actor
//		GameObject id "c" addEnchantment(   int majorType,
//											int minorType,
//											int amount,
//											int duration );

int16 scriptGameObjectAddEnchantment(int16 *args) {
	OBJLOG(Enchant);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return EnchantObject(obj->thisID(), makeEnchantmentID(args[0], args[1], args[2]), args[3]);
}

//-----------------------------------------------------------------------
//	Add an enchantment to the object or actor
//		GameObject id "c" dispelEnchantment( int majorType, int minorType );

int16 scriptGameObjectRemoveEnchantment(int16 *args) {
	OBJLOG(Disenchant);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return DispelObjectEnchantment(obj->thisID(), makeEnchantmentID(args[0], args[1], 0));
}

//-----------------------------------------------------------------------
//	Locates an enchantment object within the actor
//		GameObject id "c" findEnchantment( int majorType, int minorType );

int16 scriptGameObjectFindEnchantment(int16 *args) {
	OBJLOG(FindEnchantment);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return FindObjectEnchantment(obj->thisID(), makeEnchantmentID(args[0], args[1], 0));
}

//-----------------------------------------------------------------------
//  Determines if this object is currently in use.
//    int "c" inUse( void );

int16 scriptGameObjectInUse(int16 *) {
	OBJLOG(InUse);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	return obj->proto()->isObjectBeingUsed(obj);
}

//-----------------------------------------------------------------------
//	Get the specified scratch variable value
//		int "c" getScratchVar( int index );

//	Actor script call table

C_Call *actorCFuncList[] = {
	scriptGameObjectThisID,
	scriptGameObjectRecharge,
	scriptGameObjectGetChargeType,
	scriptActorMove,
	scriptActorMoveRel,
	scriptActorTransfer,
	scriptMoveRandom,
	scriptActorGetName,
	scriptActorSetName,
	scriptActorGetProto,
	scriptActorSetProto,
	scriptActorGetProtoClass,
	scriptActorGetScript,
	scriptActorSetScript,

	scriptGameObjectUse,
	scriptGameObjectUseOn,
	scriptGameObjectUseOnTAI,
	scriptGameObjectDrop,
	scriptGameObjectDropOn,
	scriptGameObjectDropMergeableOn,
	scriptGameObjectDropOnTAI,

	scriptActorSay,
	scriptActorSayText,
	scriptActorObjectType,
	scriptActorCopyObject,

	scriptGameObjectIsActivated,

	scriptActorGetOpen,
	scriptActorGetLocked,
	scriptActorGetImportant,
	scriptActorSetImportant,
	scriptActorGetScavengable,
	scriptActorSetScavengable,

	scriptGameObjectAddTimer,
	scriptGameObjectAddStdTimer,
	scriptGameObjectRemoveTimer,
	scriptGameObjectRemoveAllTimers,

	scriptGameObjectAddProtaganistSensor,
	scriptGameObjectAddSpecificActorSensor,
	scriptGameObjectAddSpecificObjectSensor,
	scriptGameObjectAddActorPropertySensor,
	scriptGameObjectAddObjectPropertySensor,
	scriptGameObjectAddEventSensor,
	scriptGameObjectRemoveSensor,
	scriptGameObjectRemoveAllSensors,

	scriptGameObjectCanSenseProtaganist,
	scriptGameObjectCanSenseSpecificActor,
	scriptGameObjectCanSenseSpecificObject,
	scriptGameObjectCanSenseActorProperty,
	scriptGameObjectCanSenseObjectProperty,

	scriptGameObjectGetActualScript,
	scriptGameObjectGetProtoScript,

	scriptGameObjectGetMass,
	scriptGameObjectSetMass,

	scriptGameObjectGetExtra,
	scriptGameObjectSetExtra,

	scriptGameObjectDeepCopy,
	scriptGameObjectAddEnchantment,
	scriptGameObjectRemoveEnchantment,
	scriptGameObjectFindEnchantment,

	scriptGameObjectInUse,

	scriptActorGetScratchVar,
	scriptActorSetScratchVar,

	scriptActorGetDisposition,
	scriptActorSetDisposition,

	scriptActorGetSkill,
	scriptActorSetSkill,
	scriptActorGetBaseSkill,
	scriptActorSetBaseSkill,

	scriptActorGetVitality,
	scriptActorSetVitality,
	scriptActorGetBaseVitality,
	scriptActorSetBaseVitality,

	scriptActorGetMana,
	scriptActorSetMana,
	scriptActorGetBaseMana,
	scriptActorSetBaseMana,

	scriptActorGetSchedule,
	scriptActorSetSchedule,

	scriptActorLobotomize,
	scriptActorDelobotomize,
	scriptActorIsActionAvailable,
	scriptActorSetAction,
	scriptActorAnimationFrames,
	scriptActorNextAnimationFrame,
	scriptActorFace,
	scriptActorFaceTowards,
	scriptActorTurn,
	scriptActorTurnTowards,
	scriptActorWalk,

	scriptActorAssignPatrolRoute,
	scriptActorAssignPartialPatrolRoute,
	scriptActorAssignBeNearLocation,
	scriptActorAssignBeNearActor,
	scriptActorAssignKillActor,
	scriptActorAssignTetheredWander,
	scriptActorAssignAttend,
	scriptActorRemoveAssignment,

	scriptActorBandWith,
	scriptActorDisband,
	scriptActorGetLeader,
	scriptActorNumFollowers,
	scriptActorGetFollower,

	scriptActorUseKnowledge,
	scriptActorAddKnowledge,
	scriptActorDeleteKnowledge,
	scriptActorAddMissionKnowledge,
	scriptActorDeleteMissionKnowledge,

	scriptActorDeductPayment,
	scriptActorCountPayment,

	scriptActorAcceptHealing,
	scriptActorAcceptDamage,
	scriptActorImNotQuiteDead,
};

CallTable actorCFuncs = {actorCFuncList, ARRAYSIZE(actorCFuncList), 0};

} // namespace Saga2
