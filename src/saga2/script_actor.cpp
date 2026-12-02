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

#include "saga2/script_actor.h"
namespace Saga2 {
int16 scriptActorGetScratchVar(int16 *args) {
	OBJLOG(GetScratchVar);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->_scriptVar[args[0]];
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Set the specified scratch variable to a new value
//		int "c" setScratchVar( int index, int newVal );

int16 scriptActorSetScratchVar(int16 *args) {
	OBJLOG(SetScratchVar);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;
		int16 oldVal = a->_scriptVar[args[0]];

		a->_scriptVar[args[0]] = args[1];

		return oldVal;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Return this actor's disposition
//		int "c" getDisposition( void );

int16 scriptActorGetDisposition(int16 *args) {
	OBJLOG(GetDisposition);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->getDisposition();
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Set this actor's disposition
//		int "c" setDisposition( int newDisp );

int16 scriptActorSetDisposition(int16 *args) {
	OBJLOG(SetDisposition);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->setDisposition(args[0]);
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Get the value of a specified skill
//		int "c" getSkill( int skillID );

int16 scriptActorGetSkill(int16 *args) {
	OBJLOG(GetSkill);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->getStats()->skill(args[0]);
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Set a specified skill to a specified value
//		int "c" setSkill( int skillID, int newVal );

int16 scriptActorSetSkill(int16 *args) {
	OBJLOG(SetSkill);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;
		uint8 &skillRef = a->getStats()->skill(args[0]);
		uint8 oldVal = skillRef;

		skillRef = args[1];

		return oldVal;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Get the value of a specified base skill
//		int "c" getBaseSkill( int skillID );

int16 scriptActorGetBaseSkill(int16 *args) {
	OBJLOG(GetBaseSkill);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->getBaseStats()->skill(args[0]);
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Set a specified base skill to a specified value
//		int "c" setBaseSkill( int skillID, int newVal );

int16 scriptActorSetBaseSkill(int16 *args) {
	OBJLOG(SetBaseSkill);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;
		uint8 &skillRef = a->getBaseStats()->skill(args[0]);
		uint8 oldVal = skillRef;

		//  If not a player actor, do nothing
		if (isPlayerActor(a))
			skillRef = args[1];

		return oldVal;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Get the value of the actor's vitality
//		int "c" getVitality( void );

int16 scriptActorGetVitality(int16 *) {
	OBJLOG(GetVitality);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		debugC(2, kDebugScripts, " - value = %d", a->getStats()->vitality);
		return a->getStats()->vitality;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Set the actor's vitality to a specified value
//		int "c" setVitality( int newVal );

int16 scriptActorSetVitality(int16 *args) {
	OBJLOG(SetVitality);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		if (a->_godmode)
			return 0;

		int16 &vitalityRef = a->getStats()->vitality;
		int16 oldVal = vitalityRef;
		PlayerActorID pID;
		debugC(2, kDebugScripts, " - value = %d", args[0]);

		vitalityRef = args[0];
		if (actorToPlayerID(a, pID))
			updateBrotherControls(pID);

		return oldVal;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Get the value of the actor's base vitality
//		int "c" getBaseVitality( void );

int16 scriptActorGetBaseVitality(int16 *) {
	OBJLOG(GetBaseVitality);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->getBaseStats()->vitality;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Set the actor's base vitality to a specified value
//		int "c" setBaseVitality( int newVal );

int16 scriptActorSetBaseVitality(int16 *args) {
	OBJLOG(SetBaseVitality);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;
		int16 &vitalityRef = a->getBaseStats()->vitality;
		int16 oldVal = vitalityRef;
		PlayerActorID pID;

		//  If not a player actor, do nothing
		if (actorToPlayerID(a, pID)) {
			vitalityRef = args[0];
			updateBrotherControls(pID);
		}

		return oldVal;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Get the value of the specified color of mana
//		int "c" getMana( int manaID );

int16 scriptActorGetMana(int16 *args) {
	OBJLOG(GetMana);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->getStats()->mana(args[0]);
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Set the specified mana to the specified value
//		int "c" setMana( int manaID, int newVal );

int16 scriptActorSetMana(int16 *args) {
	OBJLOG(SetMana);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;
		int16 &manaRef = a->getStats()->mana(args[0]);
		int16 oldVal = manaRef;
		PlayerActorID pID;

		manaRef = args[1];
		if (actorToPlayerID(a, pID))
			updateBrotherControls(pID);

		return oldVal;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Get the value of the specified color of base mana
//		int "c" getBaseMana( int manaID );

int16 scriptActorGetBaseMana(int16 *args) {
	OBJLOG(GetBaseMana);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->getBaseStats()->mana(args[0]);
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Set the specified base mana to the specified value
//		int "c" setBaseMana( int manaID, int newVal );

int16 scriptActorSetBaseMana(int16 *args) {
	OBJLOG(SetBaseMana);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;
		int16 &manaRef = a->getBaseStats()->mana(args[0]);
		int16 oldVal = manaRef;
		PlayerActorID pID;

		//  If not a player actor, do nothing
		if (isPlayerActor(a))
			manaRef = args[1];
		if (actorToPlayerID(a, pID))
			updateBrotherControls(pID);

		return oldVal;
	}

	return 0;
}

//-----------------------------------------------------------------------
//  Get actor's schedule
//		int "c" getSchedule( void );

int16 scriptActorGetSchedule(int16 *args) {
	OBJLOG(GetSchedule);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->_schedule;
	}

	return 0;
}

//-----------------------------------------------------------------------
//  Set actor's schedule -- also returns old schedule
//		int "c" setSchedule( int schedule );

int16 scriptActorSetSchedule(int16 *args) {
	OBJLOG(SetSchedule);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;
		uint16 oldSchedule = a->_schedule;

		a->_schedule = (uint16)args[0];

		if (a->getAssignment() != nullptr)
			delete a->getAssignment();

		return (int16)oldSchedule;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Lobotomize the actor
//		void "c" lobotomize( void );

int16 scriptActorLobotomize(int16 *args) {
	OBJLOG(Lobotomize);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		a->lobotomize();
	}

	return 0;
}

//-----------------------------------------------------------------------
//	De-lobotomize the actor
//		void "c" delobotomize( void );

int16 scriptActorDelobotomize(int16 *args) {
	OBJLOG(Delobotomize);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		a->delobotomize();
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Determine if an action is available
//		int "c" isActionAvailable( int action, int anyDir );

int16 scriptActorIsActionAvailable(int16 *args) {
	OBJLOG(IsActionAvailable);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->isActionAvailable(args[0], args[1]);
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Set the current animation for this actor.  Returns the number
//	of poses in the sequence, or 0 if there are no poses in the
//	sequence.
//		int "c" setAction( int action, int flags );

int16 scriptActorSetAction(int16 *args) {
	OBJLOG(SetAction);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->setAction(args[0], args[1]);
	}

	return 0;
}

//-----------------------------------------------------------------------
//  Return the number of animation frames in the specified action
//  for the specified direction.
//		int "c" animationFrames( int action, int dir );

int16 scriptActorAnimationFrames(int16 *args) {
	OBJLOG(AnimationFrames);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->animationFrames(args[0], args[1]);
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Update the current animation sequence to the next frame.
//	Returns true if there are more animation frames in the current
//	sequence.
//		int "c" nextAnimationFrame( void );

int16 scriptActorNextAnimationFrame(int16 *args) {
	OBJLOG(NextAnimationFrame);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->nextAnimationFrame();
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Causes actor to face in a new direction, and returns old actor facing
//		int "c" face( int direction );

int16 scriptActorFace(int16 *args) {
	OBJLOG(Face);
	int16 oldFacing = 0;

	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		oldFacing = a->_currentFacing;

		a->_currentFacing = args[0] & 7;
	}

	return oldFacing;
}

//-----------------------------------------------------------------------
//	Causes actor to face towards another object or actor,
//	returns old facing
//		int "c" faceTowards( GameObject id );

int16 scriptActorFaceTowards(int16 *args) {
	OBJLOG(FaceTowards);
	int16 oldFacing = 0;

	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		assert(isObject(args[0]) || isActor(args[0]));

		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		oldFacing = a->_currentFacing;

		a->_currentFacing =
			(GameObject::objectAddress(args[0])->getLocation() - a->getLocation()).quickDir();
	}

	return oldFacing;
}

//-----------------------------------------------------------------------
//	Causes actor to turn to a new direction.
//		int "c" turn( int direction, int flags );

int16 scriptActorTurn(int16 *args) {
	OBJLOG(Turn);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		if (a->isDead())
			return 0;

		uint16 flags = args[1];

		if (flags & kMoveWait) {
			thisThread->waitForEvent(Thread::kWaitOther, nullptr);
			MotionTask::turn(getThreadID(thisThread), *a, args[0] & 7);
		} else {
			MotionTask::turn(*a, args[0] & 7);
			return kMotionStarted;
		}
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Causes actor to turn towards another object or actor.
//		int "c" turnTowards( GameObject id, int flags );

int16 scriptActorTurnTowards(int16 *args) {
	OBJLOG(TurnTowards);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		assert(isObject(args[0]) || isActor(args[0]));

		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		if (a->isDead())
			return 0;

		uint16 flags = args[1];
		Direction dir;

		dir = (GameObject::objectAddress(args[0])->getLocation() - a->getLocation()).quickDir();

		if (flags & kMoveWait) {
			thisThread->waitForEvent(Thread::kWaitOther, nullptr);
			MotionTask::turn(getThreadID(thisThread), *a, dir);
		} else {
			MotionTask::turn(*a, dir);
			return kMotionStarted;
		}
	}

	return 0;
}
//-----------------------------------------------------------------------
//	Walk the actor to a point
//		int "c" walk( int u, int v, int z, int flags );

int16 scriptActorWalk(int16 *args) {
	OBJLOG(Walk);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		if (a->isDead())
			return 0;

		TilePoint dest(args[0], args[1], args[2]);
		uint16 flags = args[3];

		if (flags & kMoveWait) {
			thisThread->waitForEvent(Thread::kWaitOther, nullptr);
			MotionTask::walkToDirect(getThreadID(thisThread), *a, dest, flags & kMoveRun);
		} else {
			MotionTask::walkToDirect(*a, dest, flags & kMoveRun);
			return kMotionStarted;
		}
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Constructs a patrol route assignment for this actor.  Optional fourth
//	parameter specifies the starting waypoint.
//		int "c" assignPatrolRoute(
//			int until,
//			int routeNo,
//			int flags,
//			... );

int16 scriptActorAssignPatrolRoute(int16 *args) {
	OBJLOG(AssignPatrolRoute);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		//  Delete the actor's current assignment
		if (a->getAssignment() != nullptr)
			delete a->getAssignment();

		if (new PatrolRouteAssignment(a, (uint16)args[0] * CalendarTime::kFramesPerHour, args[1],
									  (uint8)args[2],
									  thisThread->_argCount >= 4 ? args[3] : -1) != nullptr)
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------
//	Assign a patrol route and specify the beginning and ending waypoints
//		int "c" assignPartialPatrolRoute(
//			int untilHour,
//			int routeNo,
//			int flags,
//			int startingWayPoint,
//			int endingWayPoint );

int16 scriptActorAssignPartialPatrolRoute(int16 *args) {
	OBJLOG(AssignPartialPatrolRoute);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		//  Delete the actor's current assignment
		if (a->getAssignment() != nullptr)
			delete a->getAssignment();

		if (new PatrolRouteAssignment(a, (uint16)args[0] * CalendarTime::kFramesPerHour, args[1],
									  (uint8)args[2], args[3], args[4]) != nullptr)
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------
//	Assign this actor to hunt to be near a location.  The range
//	parameter specifies how close to be near the target.
//		int "c" assignBeNearLocation(
//			int    untilHour,
//			int    targetU,
//			int    targetV,
//			int    targetZ,
//			int    range );

int16 scriptActorAssignBeNearLocation(int16 *args) {
	OBJLOG(AssignBeNearLocation);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;
		TilePoint targetLoc = TilePoint(args[1], args[2], args[3]);

		//  Delete the actor's current assignment
		if (a->getAssignment() != nullptr)
			delete a->getAssignment();

		if (new HuntToBeNearLocationAssignment(a, args[0], targetLoc, args[4]) != nullptr)
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------
//	Assign this actor to hunt to be near another actor.
//	where the target actor is.
//		int "c" assignBeNearActor(
//			int            until,
//			Actor id   target,
//			int            range,
//			int            track );

int16 scriptActorAssignBeNearActor(int16 *args) {
	OBJLOG(AssignBeNearActor);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		assert(isActor(args[1]));

		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj, *targetActor;

		targetActor = (Actor *)GameObject::objectAddress(args[1]);

		//  Delete the actor's current assignment
		if (a->getAssignment() != nullptr)
			delete a->getAssignment();

		if (new HuntToBeNearActorAssignment(a, args[0], targetActor, args[2], args[3]) != nullptr)
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------
//	Assign this actor to kill another actor.
//		int "c" assignKillActor( int until, Actor id target, int track );

int16 scriptActorAssignKillActor(int16 *args) {
	OBJLOG(AssignKillActor);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		assert(isActor(args[1]));

		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj, *targetActor;

		targetActor = (Actor *)GameObject::objectAddress(args[1]);

		//  Delete the actor's current assignment
		if (a->getAssignment() != nullptr)
			delete a->getAssignment();

		if (new HuntToKillAssignment(a, args[0], targetActor, args[2]) != nullptr)
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------
//	Constructs a tethered wander assignment for this actor
//		int "c" assignTetheredWander(
//			int until,
//			int minU,
//			int minV,
//			int maxU,
//			int maxV );

int16 scriptActorAssignTetheredWander(int16 *args) {
	OBJLOG(AssignTetheredWander);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		//  Delete the actor's current assignment
		if (a->getAssignment() != nullptr)
			delete a->getAssignment();

		TileRegion tetherReg;
		int16 &minU = args[1], &minV = args[2], &maxU = args[3], &maxV = args[4];

		//  Normalize the coordinates
		if (maxU < minU) {
			int16 temp = maxU;
			maxU = minU;
			minU = temp;
		}
		if (maxV < minV) {
			int16 temp = maxV;
			maxV = minV;
			minV = temp;
		}

		tetherReg.min = TilePoint(minU, minV, 0);
		tetherReg.max = TilePoint(maxU, maxV, 0);

		if (new TetheredWanderAssignment(a, (uint16)args[0] * CalendarTime::kFramesPerHour,
										 tetherReg) != nullptr)
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------
//	Constructs a patrol route assignment for this actor
//		int "c" assignAttend( int frames, GameObject id obj );

int16 scriptActorAssignAttend(int16 *args) {
	OBJLOG(AssignAttend);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		//  Delete the actor's current assignment
		if (a->getAssignment() != nullptr)
			delete a->getAssignment();

		if (new AttendAssignment(
				a, (g_vm->_calendar->frameInDay() + (uint16)args[0]) % CalendarTime::kFramesPerDay,
				GameObject::objectAddress(args[1])) != nullptr)
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------
//	Remove this actor's current assignment
//		void "c" removeAssignment( void );

int16 scriptActorRemoveAssignment(int16 *args) {
	OBJLOG(removeAssignment);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		if (a->getAssignment() != nullptr)
			delete a->getAssignment();
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Bands this actor as a follower to the specified leader.
//		void "c" bandWith( Actor id leader );

int16 scriptActorBandWith(int16 *args) {
	OBJLOG(BandWith);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		assert(isActor(args[0]));

		a->bandWith((Actor *)GameObject::objectAddress(args[0]));
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Remove the actor from his current band.
//		void "c" disband( void );

int16 scriptActorDisband(int16 *) {
	OBJLOG(Disband);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		a->disband();
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Returns this actor's leader's ID.
//		Actor id "c" getLeader( void );

int16 scriptActorGetLeader(int16 *) {
	OBJLOG(GetLeader);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->_leader != nullptr ? a->_leader->thisID() : Nothing;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Returns the number of followers this actor has.
//		int "c" numFollowers( void );

int16 scriptActorNumFollowers(int16 *) {
	OBJLOG(ActorNumFollowers);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		return a->_followers != nullptr ? a->_followers->size() : 0;
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Returns the ID of the specified follower.
//		Actor id "c" getFollower( int followerNum );

int16 scriptActorGetFollower(int16 *args) {
	OBJLOG(GetFollower);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		assert(a->_followers != nullptr);
		assert(args[0] < a->_followers->size());

		return (*a->_followers)[args[0]]->thisID();
	}

	return 0;
}

//-----------------------------------------------------------------------
//	Routine that is called by actor class to use that actor's
//	knowledge list
//		int "c" useKnowledge( GameObject id );

int16 scriptActorUseKnowledge(int16 *) {
	OBJLOG(UseKnowledge);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		a->useKnowledge(thisThread->_threadArgs);
	}

	return thisThread->_threadArgs.returnVal;
}

//-----------------------------------------------------------------------
//	add knowledge package to actor
//		void "c" addKnowledge( int kpIndex );

int16 scriptActorAddKnowledge(int16 *args) {
	OBJLOG(AddKnowledge);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		a->addKnowledge(args[0]);
	}

	return 0;
}

//-----------------------------------------------------------------------
//	delete knowledge package delete actor
//		void "c" deleteKnowledge( int kpIndex );

int16 scriptActorDeleteKnowledge(int16 *args) {
	OBJLOG(DeleteKnowledge);
	if (isActor(((ObjectData *)thisThread->_thisObject)->obj)) {
		Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

		if (args[0] == 0)
			a->clearKnowledge();
		else
			a->removeKnowledge(args[0]);
	}

	return 0;
}

//-----------------------------------------------------------------------
//	add knowledge package to actor (lasts for duration of mission)
//		void "c" addMissionKnowledge( int missionID, int kpIndex );

int16 scriptActorAddMissionKnowledge(int16 *args) {
	OBJLOG(AddMissionKnowledge);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	ActiveMission *am = ActiveMission::missionAddress(args[0]);

	if (isActor(obj)) {
		return am->addKnowledgeID(obj->thisID(), args[1]);
	}
	return 0;
}

//-----------------------------------------------------------------------
//	delete mission knowledge package from actor
//		void "c" removeMissionKnowledge( int missionID, int kpIndex );

int16 scriptActorDeleteMissionKnowledge(int16 *args) {
	OBJLOG(DeleteMissionKnowledge);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;
	ActiveMission *am = ActiveMission::missionAddress(args[0]);

	if (isActor(obj)) {
		return am->removeKnowledgeID(obj->thisID(), args[1]);
	}
	return 0;
}

//-----------------------------------------------------------------------
//	Deduct gold or other payment type from actor
//		void "c" deductPayment( int paymentTypeProto, int paymentAmount );

static void deletePaymentObject(GameObject *object) {
	if (!object)
		return;
	ObjectID parent = object->IDParent();
	object->deleteObject();
	g_vm->_cnm->setUpdate(parent);
}

static int32 findPayment(RecursiveContainerIterator &iter, ProtoObj *currencyProto,
						 int32 paymentAmount, bool mergeable) {
	int32 paymentFound = 0;
	GameObject *obj;
	ObjectID id;
	//  See if he has enough currency
	for (id = iter.first(&obj); id != Nothing; id = iter.next(&obj)) {
		//  For each object of appropriate currency type
		if (!isObject(id) || obj->proto() != currencyProto)
			continue;
		if (mergeable)
			paymentFound += obj->getExtra();
		else
			paymentFound++;

		if (paymentFound >= paymentAmount)
			break;
	}

	return paymentFound;
}

int16 scriptActorDeductPayment(int16 *args) {
	OBJLOG(DeductPayment);
	Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

	ProtoObj *currencyProto = g_vm->_objectProtos[args[0]];
	int32 paymentAmount = args[1];
	int32 paymentFound = 0;
	GameObject *obj, *delObj = nullptr;
	ObjectID id;
	bool mergeable = currencyProto->flags & ResourceObjectPrototype::kObjPropMergeable;

	RecursiveContainerIterator iter(a);

	paymentFound = findPayment(iter, currencyProto, paymentAmount, mergeable);

	//  If he doesn't have enough, return false.
	if (paymentFound < paymentAmount)
		return false;

	//  Now, deduct the actual currency
	for (id = iter.first(&obj); id != Nothing; id = iter.next(&obj)) {
		//  If the object is valid currency
		if (!isObject(id) || obj->proto() != currencyProto)
			continue;
		//  Mergeable object use the mass count
		if (mergeable) {
			int massCount = obj->getExtra();

			if (massCount > paymentAmount) {
				obj->setExtra(massCount - paymentAmount);
				g_vm->_cnm->setUpdate(obj->IDParent());
				break;
			}
			deletePaymentObject(delObj);
			paymentAmount -= massCount;
			delObj = obj;
			if (paymentAmount == 0)
				break;

		} else {
			//  Non-mergeable objects count as 1
			paymentAmount--;
			deletePaymentObject(delObj);
			delObj = obj;
		}
	}

	deletePaymentObject(delObj);

	//  Payment succeeded!
	return true;
}

//-----------------------------------------------------------------------
//	Count the amount of gold or other payment type actor has
//		void "c" countPayment( int paymentTypeProto );

int16 scriptActorCountPayment(int16 *args) {
	OBJLOG(CountPayment);
	Actor *a = (Actor *)((ObjectData *)thisThread->_thisObject)->obj;

	ProtoObj *currencyProto = g_vm->_objectProtos[args[0]];
	int32 paymentFound = 0;
	GameObject *obj = nullptr;
	ObjectID id;
	bool mergeable = currencyProto->flags & ResourceObjectPrototype::kObjPropMergeable;

	RecursiveContainerIterator iter(a);

	for (id = iter.first(&obj); id != Nothing; id = iter.next(&obj)) {
		if (isObject(id) && obj->proto() == currencyProto) {
			if (mergeable)
				paymentFound += obj->getExtra();
			else
				paymentFound++;
		}
	}

	return paymentFound;
}

//-----------------------------------------------------------------------
//	Physician, heal thyself...
//		void "c" acceptHealing( int amt );

int16 scriptActorAcceptHealing(int16 *args) {
	OBJLOG(acceptHealing);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	obj->acceptHealing(obj->thisID(), args[0]);
	return 0;
}

//-----------------------------------------------------------------------
//	Hurt me!
//		void "c" acceptDamage( GameObject id enactor, absDamage, type );

int16 scriptActorAcceptDamage(int16 *args) {
	OBJLOG(acceptHealing);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	obj->acceptDamage(args[0], args[1], (enum effectDamageTypes)args[2]);
	return 0;
}

//-----------------------------------------------------------------------
//	Resurrect
//		void "c" imNotQuiteDead( void );

int16 scriptActorImNotQuiteDead(int16 *args) {
	OBJLOG(imNotQuiteDead);
	GameObject *obj = ((ObjectData *)thisThread->_thisObject)->obj;

	if (isActor(obj)) {
		((Actor *)obj)->imNotQuiteDead();
	}

	return 0;
}

//-----------------------------------------------------------------------
} // namespace Saga2
