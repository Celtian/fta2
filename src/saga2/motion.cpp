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

//  Turns on visual debugging aids
#define VISUAL1     0

/* ===================================================================== *
   Globals
 * ===================================================================== */

bool    interruptableMotionsPaused;

/* ===================================================================== *
   Test Functions
 * ===================================================================== */

bool unstickObject(GameObject *obj);
int32 currentGamePerformance();

/* ===================================================================== *
   Functions
 * ===================================================================== */

/*  Different motion types we want to simulate:

    Transient motions
    ~~~~~~~~~~~~~~~~~
x       Walk to Point
        Walk to Object (moving)
x       Run
        Ballistic Motion
            Jump up (vertical motion only)
            Leap to X distance
            Running Leap
x           Fall off of cliff or height
            Object Ballistic Motion
        Climb
            Climb up ladder
            Climb up Rope
            Climb up Ledge
        Talk & Gesture
        Give Item (requires cooperation)
        Stoop to pick up item
        Stoop to dodge
        Fight
            Cast Magic spell
            Swing High
            Swing Low
            Parry
            Lunge
            Shoot Bow
        Consume Food
x       Cycle through arbitrary frames
x           Forward
x           Backward
x           Random
x           Ping-Pong
x           Looped
x           Single
        Die

    Persistent Motions
    ~~~~~~~~~~~~~~~~~~
        Wait cycle / Twitch (not for FTA, but eventually)
        Be Dead
        Sleep
        Sit
*/


/* ===================================================================== *
    Motion Constants
 * ===================================================================== */

const StaticTilePoint dirTable[8] = {
	{ 2,  2, 0},
	{ 0,  3, 0},
	{-2,  2, 0},
	{-3,  0, 0},
	{-2, -2, 0},
	{ 0, -3, 0},
	{ 2, -2, 0},
	{ 3,  0, 0}
};

//  Incremental direction table
const StaticTilePoint incDirTable[8] = {
	{ 1,  1, 0},
	{ 0,  1, 0},
	{-1,  1, 0},
	{-1,  0, 0},
	{-1, -1, 0},
	{ 0, -1, 0},
	{ 1, -1, 0},
	{ 1,  0, 0}
};

extern uint16   uMaxMasks[4],
       uMinMasks[4],
       vMaxMasks[4],
       vMinMasks[4];

extern SpellStuff *spellBook;

/* ===================================================================== *
   PathMinder
 * ===================================================================== */

int32 getPathFindIQ(GameObject *obj) {
	int32 pfIQ = 50;
	if (isActor(obj)) {
		Actor   *a = (Actor *)obj;

		if (a == getCenterActor())
			pfIQ = 400;
		else if (isPlayerActor(a))
			pfIQ = 300;
		else {
			if (objRoofRipped(obj))
				pfIQ = 75;
			else if (a->_disposition == 1)
				pfIQ = 250;
			else
				pfIQ = 100;
			if (g_vm->_rnd->getRandomNumber(9) == 5)
				pfIQ += 200;

		}
		int32 p = clamp(50, currentGamePerformance(), 200);
		pfIQ = (pfIQ * p) / 200;
	}



	return pfIQ;
}

/* ===================================================================== *
   Utility functions
 * ===================================================================== */

//  This subroutine detects if the actor has landed on an active
//  tile, and checks to see if the active tile's script should
//  be triggered.

void setObjectSurface(GameObject *obj, StandingTileInfo &sti) {
	ActiveItemID    tagID = sti.surfaceTAG != nullptr
	                        ?   sti.surfaceTAG->thisID()
	                        :   NoActiveItem;

	if (!(sti.surfaceRef.flags & kTrTileSensitive))
		tagID = NoActiveItem;

	if (obj->_data.currentTAG != tagID) {
		ObjectID    objID = obj->thisID(),
		            enactorID = isActor(objID) ? objID : Nothing;

		if (obj->_data.currentTAG != NoActiveItem) {
			ActiveItem  *oldTAG =
			    ActiveItem::activeItemAddress(obj->_data.currentTAG);

			oldTAG->release(enactorID, objID);

			obj->_data.currentTAG = NoActiveItem;
		}

		if (tagID != NoActiveItem) {
			if (sti.surfaceTAG->trigger(enactorID, objID))
				obj->_data.currentTAG = tagID;
		}
	}
}

//  Special code to avoid actors sticking in walls, which occasionally
//  happens due to the point-sampled nature of the environment.

bool unstickObject(GameObject *obj) {
	assert(isObject(obj) || isActor(obj));

	TilePoint       pos;
	int16           mapNum;
	bool            outside;

	mapNum = obj->getMapNum();
	outside = objRoofID(obj, mapNum, obj->getLocation()) == 0;

	if (checkBlocked(obj, obj->getLocation()) == kBlockageNone)
		return false;

#if 1
#if DEBUG
	WriteStatusF(9, "Unsticking");
#endif
	//  A stochastic unsticker, written by Talin
	//  Basically, it tightens the constraints each time a solution
	//  is found.
	int32           radius = 256;
	int16           objZ = obj->getLocation().z;
	TilePoint       bestPos;

	for (int tries = 128; tries >= 0; tries--) {
		int32       dx = g_vm->_rnd->getRandomNumber(radius * 2) - radius,
		            dy = g_vm->_rnd->getRandomNumber(radius * 2) - radius,
		            dz = g_vm->_rnd->getRandomNumber(radius * 2) - radius;
		int16       tHeight;

		//  Compute the actual _data.location of the new point
		pos = obj->getLocation() + TilePoint(dx, dy, dz);

		//  Get the surface height at that point
		tHeight = tileSlopeHeight(pos, obj);

		//  If the surface height is too far away from the sample
		//  height, then ignore it.
		if (tHeight > pos.z + kMaxStepHeight
		        ||  tHeight < pos.z - kMaxStepHeight * 4) continue;

		//  Recompute the coordinate
		dz = tHeight - objZ;

		//  If under the same roof, and no blockages...

		if (outside == (objRoofID(obj, mapNum, pos) == 0)
		        &&  checkBlocked(obj, pos) == kBlockageNone) {
			int32   newRadius;

			//  Then this is the best one found so far.

			//  Set new radius to maximum of abs of the 3 coords, minus 1
			//  (Because we want solution to converge faster)
			newRadius = MAX(MAX(ABS(dx), ABS(dy)), ABS(dz)) - 1;
			if (newRadius < radius) {
				radius = newRadius;

				//  Each time radius gets reduced, we try a few more times
				//  to find a better solution.
				tries = radius * 2 + 8;
			}

			pos.z = tHeight;
			bestPos = pos;
		}
	}

	if (radius < 128) {
#if DEBUG
		WriteStatusF(9, "Unstick Dist: %d", radius);
#endif
		obj->move(bestPos);
		return true;
	}

#else
	for (dist = 4; dist < 64; dist += 4) {
		int         level;

		for (level = 0; level < dist / 2; level++) {
			bool    up = (level & 1) == 0;

			height = 8 * (up ? level >> 1 : -1 - (level >> 1));

			for (dir = 0; dir < 8; dir++) {
				pos = obj->getLocation() + (dirTable[dir] * dist);
				pos.z += height;

				if (outside == (objRoofID(obj, mapNum, pos) == 0)
				        &&  checkBlocked(obj, pos) == kBlockageNone) {
					int16       tHeight;

					tHeight = tileSlopeHeight(pos, obj);
					if (tHeight <= pos.z + kMaxStepHeight
					        &&  tHeight >= pos.z - kMaxStepHeight * 4) {
						pos.z = tHeight;
						obj->move(pos);
						return true;
					}
				}
			}
		}
	}
#endif
#if DEBUG
	WriteStatusF(9, "Unstick Failed!");
#endif
	return true;
}

//  Calculates the direction of a missile based upon the velocity vector
uint8 missileDir(const TilePoint &vector) {
	return (((ptToAngle(vector.u, vector.v) + 8) >> 4) - 2) & 0xF;
}

//  Computes the frames needed to turn from one direction to another
uint8 computeTurnFrames(Direction fromDir, Direction toDir) {
	Direction       relDir = (toDir - fromDir) & 0x7;

	return relDir <= 4 ? relDir : 8 - relDir;
}

/* ===================================================================== *
   MotionTaskList member functions
 * ===================================================================== */

//-----------------------------------------------------------------------
//	Initialize the MotionTaskList

MotionTaskList::MotionTaskList() {
	_nextMT = _list.end();
}

MotionTaskList::MotionTaskList(Native::SeekableReadStream *stream) {
	read(stream);
	_nextMT = _list.end();
}


void MotionTaskList::read(Native::InSaveFile *in) {
	int16 motionTaskCount;
	//  Retrieve the motion task count
	motionTaskCount = in->readSint16LE();

	for (int i = 0; i < motionTaskCount; i++) {
		MotionTask *mt;

		mt = new MotionTask(); // Initialize unused archived fields deterministically.
		_list.push_back(mt);

		mt->read(in);
	}
}

//-----------------------------------------------------------------------
//	Return the number of bytes needed to archive the motion tasks
//	in a buffer

int32 MotionTaskList::archiveSize() {
	//  Initilialize with sizeof motion task count
	int32       size = sizeof(int16);

	for (Native::List<MotionTask *>::iterator it = _list.begin(); it != _list.end(); ++it)
		size += (*it)->archiveSize();

	return size;
}

void MotionTaskList::write(Native::MemoryWriteStreamDynamic *out) {
	int16 motionTaskCount = _list.size();

	//  Store the motion task count
	out->writeSint16LE(motionTaskCount);

	//  Archive the active motion tasks
	for (Native::List<MotionTask *>::iterator it = _list.begin(); it != _list.end(); ++it)
		(*it)->write(out);
}

//-----------------------------------------------------------------------
//	Cleanup the motion tasks

void MotionTaskList::cleanup() {
	for (Native::List<MotionTask *>::iterator it = _list.begin(); it != _list.end(); ++it) {
		abortPathFind(*it);
		(*it)->_pathFindTask = nullptr;

		delete *it;
	}

	_list.clear();
 collectRetired();
 _nextMT=_list.end();
}

void MotionTaskList::collectRetired() { for(auto task:_retired)delete task;_retired.clear(); }

//-----------------------------------------------------------------------
//	Get a new motion task, if there is one available, and initialize it.

MotionTask *MotionTaskList::newTask(GameObject *obj) {
	MotionTask *mt = nullptr;

	//  Check see if there's already motion associated with this object.
	for (Native::List<MotionTask *>::iterator it = _list.begin(); it != _list.end(); ++it) {

		if ((*it)->_object == obj) {
			mt = *it;
			wakeUpThread(mt->_thread, kMotionInterrupted);
			mt->_thread = NoThread;

			break;
		}
	}

	if (mt == nullptr) {
		mt = new MotionTask(); // Initialize unused archived fields deterministically.

		mt->_object = obj;
		mt->_motionType = mt->_prevMotionType = MotionTask::kMotionTypeNone;
		mt->_pathFindTask = nullptr;
		mt->_pathCount = -1;
		mt->_flags = 0;
		mt->_velocity = TilePoint(0, 0, 0);
		mt->_immediateLocation = mt->_finalTarget = obj->getLocation();
		mt->_thread = NoThread;

		mt->_targetObj = nullptr;
		mt->_targetTAG = nullptr;
		mt->_spellObj = nullptr;

		_list.push_back(mt);

		if (isActor(obj))
			((Actor *)obj)->_moveTask = mt;
	}

	obj->_data.objectFlags |= kObjectMoving;

	return mt;
}

/* ===================================================================== *
   MotionTask member functions
 * ===================================================================== */

void MotionTask::remove(int16 returnVal) {
	// Death callbacks can retire the same motion before updatePositions finishes it.
	// Ignore a second removal before it can repeat RNG, wakeups or deferred deletion.
	const auto &active = g_vm->_mTaskList->_list;
	if (std::find(active.begin(), active.end(), this) == active.end())
		return;

	if (g_vm->_mTaskList->_nextMT != g_vm->_mTaskList->_list.end() && *(g_vm->_mTaskList->_nextMT) == this)
		++g_vm->_mTaskList->_nextMT;

	_object->_data.objectFlags &= ~kObjectMoving;
	if (objObscured(_object))
		_object->_data.objectFlags |= kObjectObscured;
	else
		_object->_data.objectFlags &= ~kObjectObscured;

	if (isActor(_object)) {
		Actor   *a = (Actor *)_object;

		a->_moveTask = nullptr;
		a->_cycleCount = g_vm->_rnd->getRandomNumber(19);

		//  Make sure the actor is not left in a permanently
		//  uninterruptable state with no motion task to reset it
		if (a->isPermanentlyUninterruptable())
			a->setInterruptablity(true);
	}

	g_vm->_mTaskList->_list.remove(this);
 g_vm->_mTaskList->_retired.push_back(this);

	abortPathFind(this);
	_pathFindTask = nullptr;

	wakeUpThread(_thread, returnVal);
}

//-----------------------------------------------------------------------
//	Determine the immediate target _data.location

TilePoint MotionTask::getImmediateTarget() {
	if (_immediateLocation != Nowhere)
		return _immediateLocation;

	Direction       dir;

	//  If the wandering then simply go in the direction the actor is
	//  facing, else if avoiding a block go in the previously selected
	//  random direction
	if (_flags & kMfAgitated)
		dir = _direction;
	else
		dir = ((Actor *)_object)->_currentFacing;

	return  _object->_data.location
	        +   incDirTable[dir] * kTileUVSize;
}

//-----------------------------------------------------------------------
//	This calculates the velocity for a ballistic motion

void MotionTask::calcVelocity(const TilePoint &vector,  int16 turns) {
	TilePoint   veloc;

	// Here is the formula for calculating the velocity Z vector

	// Vz = - 1/2gt + 1/t(Dz - Sz)

	// Vz = Velocity Z Coords
	// g  = gravity
	// t  = turns
	// Dz = Destination Z Coords
	// Sz = Source Z Coords

	veloc.u = vector.u / turns;
	veloc.v = vector.v / turns;

	//  This is used in ballistic motion to make up for rounding

	_steps = turns;
	_uFrac = vector.u % turns;
	_vFrac = vector.v % turns;
	_uErrorTerm = 0;
	_vErrorTerm = 0;

	veloc.z = ((kGravity * turns) >> 1) + vector.z / turns;
	_velocity = veloc;
}

//-----------------------------------------------------------------------
//	This initiates a motion task for turning an actor

void MotionTask::giveAction() {
	Actor *a = (Actor *)_object;
	Direction targetDir = (_targetObj->getLocation() - a->getLocation()).quickDir();

	if (_flags & kMfReset) {
		a->setAction(kActionGiveItem, 0);
		_flags &= ~kMfReset;
	}

	if (a->_currentFacing != targetDir)
		a->turn(targetDir);
	else if (a->nextAnimationFrame())
		remove(kMotionCompleted);
}

//  Set up specified animation and run through the frames
void MotionTask::genericAnimationAction(uint8 actionType) {
	Actor *const a = (Actor *)_object;

	if (_flags & kMfReset) {
		a->setAction(actionType, 0);
		_flags &= ~kMfReset;
	} else if (a->nextAnimationFrame())
		remove(kMotionCompleted);
}

//  This class is specifically designed to aid in the selection of
//  of a combat motion type from a selected subset
bool MotionTask::talkAction() {
	Actor *a = (Actor *)_object;
	if (_flags & kMfReset) {
		a->setAction(kActionStand, 0);
		a->_cycleCount = g_vm->_rnd->getRandomNumber(3);
		_flags &= ~(kMfReset | kMfNextAnim);
	}
	if (a->_cycleCount == 0) {
		a->setAction(kActionTalk, 0);
		_flags |= kMfNextAnim;
		a->_cycleCount = -1;
	} else if (_flags & kMfNextAnim) {
		if (a->nextAnimationFrame()) {
			a->setAction(kActionStand, 0);
			a->_cycleCount = g_vm->_rnd->getRandomNumber(3);
			_flags &= ~kMfNextAnim;
		}
	} else
		a->_cycleCount--;
	return false;
}

void MotionTask::resumeWalkAfterLanding(Native::List<MotionTask *>::iterator it) {
	_motionType = _prevMotionType;
	if (_flags & kMfPathFind)
		changeTarget(_finalTarget, (_flags & kMfRequestRun) != 0);
	else
		changeDirectTarget(_finalTarget, (_flags & kMfRequestRun) != 0);
	g_vm->_mTaskList->_nextMT = it;
}

bool MotionTask::landingAction(Native::List<MotionTask *>::iterator it) {
	GameObject *obj = _object;
	Actor *a = (Actor *)_object;
	StandingTileInfo sti;
	bool moveTaskDone = false;
	if (_flags & kMfReset) {
		int16 newAction = _motionType == kMotionTypeLand ? kActionJumpUp : kActionFallBadly;

		if (!a->isActionAvailable(newAction)) {
			if (_prevMotionType == kMotionTypeWalk) {
				resumeWalkAfterLanding(it);
			}
		} else {
			a->setAction(newAction, 0);
			a->setInterruptablity(false);
			_flags &= ~kMfReset;
		}
	} else if (a->nextAnimationFrame() || (_flags & kMfInWater)) {
		if (_prevMotionType == kMotionTypeWalk) {
			resumeWalkAfterLanding(it);
		} else if (freeFall(obj->_data.location, sti) == false)
			moveTaskDone = true;
	} else {
		//  If actor was running, go through an abbreviated
		//  landing sequence by aborting the landing animation
		//  after the first frame.
		if (_prevMotionType == kMotionTypeWalk && _flags & kMfRequestRun && _runCount == 0 &&
		    !(_flags & kMfInWater)) {
			resumeWalkAfterLanding(it);
		}
	}
	return moveTaskDone;
}

bool MotionTask::jumpAction() {
	Actor *a = (Actor *)_object;
	if (_flags & kMfReset) {
		a->setAction(kActionJumpUp, 0);
		a->setInterruptablity(false);
		_flags &= ~kMfReset;
	} else if (a->nextAnimationFrame()) {
		_motionType = kMotionTypeThrown;
		a->setAction(kActionFreeFall, 0);
	}
	return false;
}

bool MotionTask::riseAction(Native::List<MotionTask *>::iterator it) {
	GameObject *obj = _object;
	Actor *a = (Actor *)_object;
	TilePoint targetVector;
	int16 targetDist;
	bool moveTaskDone = false;
	if (a->_data.location.z < _immediateLocation.z) {
		a->_data.location.z++;
		if (_flags & kMfNextAnim)
			a->nextAnimationFrame();
		_flags ^= kMfNextAnim;
	} else {
		targetVector = _finalTarget - obj->_data.location;
		targetDist = targetVector.quickHDistance();

		if (targetDist > kTileUVSize) {
			_motionType = _prevMotionType;
			_flags |= kMfReset;
			g_vm->_mTaskList->_nextMT = it;
		} else
			moveTaskDone = true;
	}
	return moveTaskDone;
}

bool MotionTask::waitAction() {
	bool moveTaskDone = false;
	if (_flags & kMfReset) {
		actionCounter = 5;
		_flags &= ~kMfReset;
	} else if (--actionCounter == 0)
		moveTaskDone = true;
	return moveTaskDone;
}

bool MotionTask::useObjectAction() {
	Actor *a = (Actor *)_object;
	//  This will be uninterrutable for 2 frames
	a->setActionPoints(2);
	_o.directObject->use(a->thisID());
	return true;
}

bool MotionTask::useObjectOnObjectAction(Native::List<MotionTask *>::iterator it) {
	Actor *a = (Actor *)_object;
	bool moveTaskDone = false;
	if (isWorld(_o.indirectObject->IDParent())) {
		if (1
#ifdef THIS_SHOULD_BE_IN_TILEMODE
		    a->inUseRange(_o.indirectObject->getLocation(), _o.directObject)
#endif
		) {
			_direction = (_o.indirectObject->getLocation() - a->getLocation()).quickDir();
			if (a->_currentFacing != _direction)
				a->turn(_direction);
			else {
				//  The actor will now be uniterruptable
				a->setActionPoints(2);
				_o.directObject->useOn(a->thisID(), _o.indirectObject->thisID());
				if (_motionType == kMotionTypeUseObjectOnObject)
					moveTaskDone = true;
				else
					g_vm->_mTaskList->_nextMT = it;
			}
		}
	} else {
		//  The actor will now be uniterruptable
		a->setActionPoints(2);
		_o.directObject->useOn(a->thisID(), _o.indirectObject->thisID());
		if (_motionType == kMotionTypeUseObjectOnObject)
			moveTaskDone = true;
		else
			g_vm->_mTaskList->_nextMT = it;
	}
	return moveTaskDone;
}

bool MotionTask::useObjectOnTAIAction(Native::List<MotionTask *>::iterator it) {
	Actor *a = (Actor *)_object;
	bool moveTaskDone = false;
	if (_flags & kMfReset) {
		TilePoint actorLoc = a->getLocation(), TAILoc;
		TileRegion TAIReg;
		ActiveItem *TAG = _o.TAI->getGroup();

		//  Compute in points the region of the TAI
		TAIReg.min.u = _o.TAI->_data.instance.u << kTileUVShift;
		TAIReg.min.v = _o.TAI->_data.instance.v << kTileUVShift;
		TAIReg.max.u = TAIReg.min.u + (TAG->_data.group.uSize << kTileUVShift);
		TAIReg.max.v = TAIReg.min.v + (TAG->_data.group.vSize << kTileUVShift);
		TAIReg.min.z = TAIReg.max.z = 0;

		//  Find the point on the TAI closest to the actor
		TAILoc.u = clamp(TAIReg.min.u, actorLoc.u, TAIReg.max.u - 1);
		TAILoc.v = clamp(TAIReg.min.v, actorLoc.v, TAIReg.max.v - 1);
		TAILoc.z = actorLoc.z;

		//  Compute the direction from the actor to the TAI
		_direction = (TAILoc - actorLoc).quickDir();
		_flags &= ~kMfReset;
	}

	if (a->_currentFacing != _direction)
		a->turn(_direction);
	else {
		//  The actor will now be uniterruptable
		a->setActionPoints(2);
		_o.directObject->useOn(a->thisID(), _o.TAI);
		if (_motionType == kMotionTypeUseObjectOnTAI)
			moveTaskDone = true;
		else
			g_vm->_mTaskList->_nextMT = it;
	}
	return moveTaskDone;
}

bool MotionTask::useObjectOnLocationAction(Native::List<MotionTask *>::iterator it) {
	Actor *a = (Actor *)_object;
	bool moveTaskDone = false;
	if (_flags & kMfReset) {
		_direction = (_targetLoc - a->getLocation()).quickDir();
		_flags &= ~kMfReset;
	}

	if (a->_currentFacing != _direction)
		a->turn(_direction);
	else {
		//  The actor will now be uniterruptable
		a->setActionPoints(2);
		_o.directObject->useOn(a->thisID(), _targetLoc);
		if (_motionType == kMotionTypeUseObjectOnLocation)
			moveTaskDone = true;
		else
			g_vm->_mTaskList->_nextMT = it;
	}
	return moveTaskDone;
}

bool MotionTask::useTAIAction() {
	Actor *a = (Actor *)_object;
	bool moveTaskDone = false;
	if (_flags & kMfReset) {
		TilePoint actorLoc = a->getLocation(), TAILoc;
		TileRegion TAIReg;
		ActiveItem *TAG = _o.TAI->getGroup();

		//  Compute in points the region of the TAI
		TAIReg.min.u = _o.TAI->_data.instance.u << kTileUVShift;
		TAIReg.min.v = _o.TAI->_data.instance.v << kTileUVShift;
		TAIReg.max.u = TAIReg.min.u + (TAG->_data.group.uSize << kTileUVShift);
		TAIReg.max.v = TAIReg.min.v + (TAG->_data.group.vSize << kTileUVShift);
		TAIReg.min.z = TAIReg.max.z = 0;

		//  Find the point on the TAI closest to the actor
		TAILoc.u = clamp(TAIReg.min.u, actorLoc.u, TAIReg.max.u - 1);
		TAILoc.v = clamp(TAIReg.min.v, actorLoc.v, TAIReg.max.v - 1);
		TAILoc.z = actorLoc.z;

		//  Compute the direction from the actor to the TAI
		_direction = (TAILoc - actorLoc).quickDir();
		_flags &= ~kMfReset;
	}

	if (a->_currentFacing != _direction)
		a->turn(_direction);
	else {
		//  The actor will now be uniterruptable
		a->setActionPoints(2);
		_o.TAI->use(a->thisID());
		moveTaskDone = true;
	}
	return moveTaskDone;
}

bool MotionTask::dropObjectAction(Native::List<MotionTask *>::iterator it) {
	Actor *a = (Actor *)_object;
	bool moveTaskDone = false;
	if (isWorld(_targetLoc._context)) {
		if (_flags & kMfReset) {
			_direction = (_targetLoc - a->getLocation()).quickDir();
			_flags &= ~kMfReset;
		}

		if (a->_currentFacing != _direction)
			a->turn(_direction);
		else {
			//  The actor will now be uniterruptable
			a->setActionPoints(2);
			_o.directObject->drop(a->thisID(), _targetLoc, moveCount);
			if (_motionType == kMotionTypeDropObject)
				moveTaskDone = true;
			else
				g_vm->_mTaskList->_nextMT = it;
		}
	} else {
		//  The actor will now be uniterruptable
		a->setActionPoints(2);
		_o.directObject->drop(a->thisID(), _targetLoc, moveCount);
		if (_motionType == kMotionTypeDropObject)
			moveTaskDone = true;
		else
			g_vm->_mTaskList->_nextMT = it;
	}

	CMassWeightIndicator::_bRedraw = true; // tell the mass/weight indicators to refresh
	return moveTaskDone;
}

bool MotionTask::dropObjectOnObjectAction(Native::List<MotionTask *>::iterator it) {
	Actor *a = (Actor *)_object;
	bool moveTaskDone = false;
	if (isWorld(_o.indirectObject->IDParent())) {
		_direction = (_o.indirectObject->getLocation() - a->getLocation()).quickDir();
		if (a->_currentFacing != _direction)
			a->turn(_direction);
		else {
			//  The actor will now be uniterruptable
			a->setActionPoints(2);
			_o.directObject->dropOn(a->thisID(), _o.indirectObject->thisID(), moveCount);
			if (_motionType == kMotionTypeDropObjectOnObject)
				moveTaskDone = true;
			else
				g_vm->_mTaskList->_nextMT = it;
		}
	} else {
		//  The actor will now be uniterruptable
		a->setActionPoints(2);
		_o.directObject->dropOn(a->thisID(), _o.indirectObject->thisID(), moveCount);
		if (_motionType == kMotionTypeDropObjectOnObject)
			moveTaskDone = true;
		else
			g_vm->_mTaskList->_nextMT = it;
	}

	CMassWeightIndicator::_bRedraw = true; // tell the mass/weight indicators to refresh
	return moveTaskDone;
}

bool MotionTask::dropObjectOnTAIAction(Native::List<MotionTask *>::iterator it) {
	Actor *a = (Actor *)_object;
	bool moveTaskDone = false;
	if (_flags & kMfReset) {
		_direction = (_targetLoc - a->getLocation()).quickDir();
		_flags &= ~kMfReset;
	}

	if (a->_currentFacing != _direction)
		a->turn(_direction);
	else {
		//  The actor will now be uniterruptable
		a->setActionPoints(2);
		_o.directObject->dropOn(a->thisID(), _o.TAI, _targetLoc);
		if (_motionType == kMotionTypeDropObjectOnTAI)
			moveTaskDone = true;
		else
			g_vm->_mTaskList->_nextMT = it;
	}
	return moveTaskDone;
}

bool MotionTask::dieAction() {
	Actor *a = (Actor *)_object;
	bool moveTaskDone = false;
	if (_flags & kMfReset) {
		if (a->isActionAvailable(kActionDie)) {
			a->setAction(kActionDie, 0);
			a->setInterruptablity(false);
			_flags &= ~kMfReset;
		} else {
			moveTaskDone = true;
			a->setInterruptablity(true);
			if (!a->hasEffect(kActorDisappearOnDeath)) {
				a->setAction(kActionDead, 0);
				a->die();
			} else {
				a->die();
				a->dropInventory();
				a->deleteObjectRecursive();
			}
		}
	} else if (a->nextAnimationFrame()) {
		moveTaskDone = true;
		a->setInterruptablity(true);
		if (!a->hasEffect(kActorDisappearOnDeath)) {
			a->setAction(kActionDead, 0);
			a->die();
		} else {
			a->die();
			a->dropInventory();
			a->deleteObjectRecursive();
		}
	}
	return moveTaskDone;
}

void MotionTask::updatePositions() {

	for (Native::List<MotionTask *>::iterator it = g_vm->_mTaskList->_list.begin(); it != g_vm->_mTaskList->_list.end(); it = g_vm->_mTaskList->_nextMT) {
		MotionTask *mt = *it;
		GameObject  *obj = mt->_object;
		ProtoObj    *proto = obj->proto();
		Actor       *a = (Actor *)obj;
		bool        moveTaskDone = false;

		g_vm->_mTaskList->_nextMT = it;
		g_vm->_mTaskList->_nextMT++;

		if (!isWorld(obj->IDParent())) {
			mt->remove();
			continue;
		}

		//  Determine if this motion should be skipped
		if (interruptableMotionsPaused
		        &&  isActor(obj)
		        &&  a->isInterruptable())
			continue;

		if (obj->_data.location.z < -(proto->height >> 2))
			mt->_flags |= kMfInWater;
		else
			mt->_flags &= ~kMfInWater;

		switch (mt->_motionType) {
		case kMotionTypeThrown:
		case kMotionTypeShot:
			mt->ballisticAction();
			break;

		case kMotionTypeWalk:
			mt->walkAction();
			break;

		case kMotionTypeClimbUp:
			mt->upLadderAction();
			break;

		case kMotionTypeClimbDown:
			mt->downLadderAction();
			break;

		case kMotionTypeTalk:
			moveTaskDone = mt->talkAction();
			break;

		case kMotionTypeLand:
		case kMotionTypeLandBadly:
			moveTaskDone = mt->landingAction(it);
			break;

		case kMotionTypeJump:
			moveTaskDone = mt->jumpAction();
			break;

		case kMotionTypeTurn:

			mt->turnAction();
			break;

		case kMotionTypeGive:

			mt->giveAction();
			break;

		case kMotionTypeRise:
			moveTaskDone = mt->riseAction(it);
			break;

		case kMotionTypeWait:
			moveTaskDone = mt->waitAction();
			break;

		case kMotionTypeUseObject:
			moveTaskDone = mt->useObjectAction();
			break;

		case kMotionTypeUseObjectOnObject:
			moveTaskDone = mt->useObjectOnObjectAction(it);
			break;

		case kMotionTypeUseObjectOnTAI:
			moveTaskDone = mt->useObjectOnTAIAction(it);
			break;

		case kMotionTypeUseObjectOnLocation:
			moveTaskDone = mt->useObjectOnLocationAction(it);
			break;

		case kMotionTypeUseTAI:
			moveTaskDone = mt->useTAIAction();
			break;

		case kMotionTypeDropObject:
			moveTaskDone = mt->dropObjectAction(it);
			break;

		case kMotionTypeDropObjectOnObject:
			moveTaskDone = mt->dropObjectOnObjectAction(it);
			break;

		case kMotionTypeDropObjectOnTAI:
			moveTaskDone = mt->dropObjectOnTAIAction(it);
			break;

		case kMotionTypeTwoHandedSwing:
			mt->twoHandedSwingAction();
			break;

		case kMotionTypeOneHandedSwing:
			mt->oneHandedSwingAction();
			break;

		case kMotionTypeFireBow:
			mt->fireBowAction();
			break;

		case kMotionTypeCastSpell:
			mt->castSpellAction();
			break;

		case kMotionTypeUseWand:
			mt->useWandAction();
			break;

		case kMotionTypeTwoHandedParry:
			mt->twoHandedParryAction();
			break;

		case kMotionTypeOneHandedParry:
			mt->oneHandedParryAction();
			break;

		case kMotionTypeShieldParry:
			mt->shieldParryAction();
			break;

		case kMotionTypeDodge:
			mt->dodgeAction();
			break;

		case kMotionTypeAcceptHit:
			mt->acceptHitAction();
			break;

		case kMotionTypeFallDown:
			mt->fallDownAction();
			break;

		case kMotionTypeDie:
			moveTaskDone = mt->dieAction();
			break;
		}
		if (moveTaskDone) mt->remove();
	}
}

//-----------------------------------------------------------------------
//	Manages any object which has no supporting surface.
//	Returns true if object is still falling.

void moveActors(int32 deltaTime) {
	MotionTask::updatePositions();
}

//-----------------------------------------------------------------------
//	Check the actor's area to see if he is intersecting ladder terrain, and
//	if so, make him climb it.

bool checkLadder(Actor *a, const TilePoint &loc) {
	TileRegion          actorTileReg;
	uint8               crossSection = a->proto()->crossSection,
	                    height = a->proto()->height;
	int16               mapNum = a->getMapNum();
	TileInfo            *ti;
	TilePoint           tileLoc;
	StandingTileInfo    sti = {nullptr, nullptr, {0, 0, 0}, 0};

	actorTileReg.min.u = (loc.u - crossSection) >> kTileUVShift;
	actorTileReg.min.v = (loc.v - crossSection) >> kTileUVShift;
	actorTileReg.max.u = (loc.u + crossSection + kTileUVMask) >> kTileUVShift;
	actorTileReg.max.v = (loc.v + crossSection + kTileUVMask) >> kTileUVShift;
	actorTileReg.min.z = actorTileReg.max.z = 0;

	TileIterator    iter(mapNum, actorTileReg);

	for (ti = iter.first(&tileLoc, &sti);
	        ti != nullptr;
	        ti = iter.next(&tileLoc, &sti)) {
		if (!(ti->combinedTerrainMask() & kTerrainLadder)) continue;

		if (sti.surfaceHeight + ti->attrs.terrainHeight < loc.z
		        ||  sti.surfaceHeight > loc.z + height)
			continue;

		uint16      footPrintMask = 0xFFFF,
		            ladderMask;
		TilePoint   subTileLoc(
		    tileLoc.u << kTileSubShift,
		    tileLoc.v << kTileSubShift,
		    0);
		TileRegion  actorSubTileReg;

		actorSubTileReg.min.u = (loc.u - crossSection) >> kSubTileShift;
		actorSubTileReg.min.v = (loc.v - crossSection) >> kSubTileShift;
		actorSubTileReg.max.u =
		    (loc.u + crossSection + kSubTileMask) >> kSubTileShift;
		actorSubTileReg.max.v =
		    (loc.v + crossSection + kSubTileMask) >> kSubTileShift;

		if (actorSubTileReg.min.u >= subTileLoc.u)
			footPrintMask &=
			    uMinMasks[actorSubTileReg.min.u - subTileLoc.u];

		if (actorSubTileReg.min.v >= subTileLoc.v)
			footPrintMask &=
			    vMinMasks[actorSubTileReg.min.v - subTileLoc.v];

		if (actorSubTileReg.max.u < subTileLoc.u + kTileSubSize)
			footPrintMask &=
			    uMaxMasks[actorSubTileReg.max.u - subTileLoc.u];

		if (actorSubTileReg.max.v < subTileLoc.v + kTileSubSize)
			footPrintMask &=
			    vMaxMasks[actorSubTileReg.max.v - subTileLoc.v];

		ladderMask =    ti->attrs.fgdTerrain == kTerrNumLadder
		                ?   ti->attrs.terrainMask
		                :   ~ti->attrs.terrainMask;

		if (footPrintMask & ladderMask) {
			if (!(~ladderMask & 0xF000)) {
				a->_currentFacing = 7;
				a->move(
				    TilePoint(
				        (tileLoc.u << kTileUVShift)
				        +   kTileUVSize
				        -   crossSection,
				        (tileLoc.v << kTileUVShift) + kTileUVSize / 2,
				        loc.z));
			} else if (!(~ladderMask & 0x000F)) {
				a->_currentFacing = 3;
				a->move(
				    TilePoint(
				        (tileLoc.u << kTileUVShift) + crossSection,
				        (tileLoc.v << kTileUVShift) + kTileUVSize / 2,
				        loc.z));
			} else if (!(~ladderMask & 0x8888)) {
				a->_currentFacing = 1;
				a->move(
				    TilePoint(
				        (tileLoc.u << kTileUVShift) + kTileUVSize / 2,
				        (tileLoc.v << kTileUVShift)
				        +   kTileUVSize
				        -   crossSection,
				        loc.z));
			} else {
				a->_currentFacing = 3;
				a->move(
				    TilePoint(
				        (tileLoc.u << kTileUVShift) + kTileUVSize / 2,
				        (tileLoc.v << kTileUVShift) + crossSection,
				        loc.z));
			}

			if (loc.z
			        <   tileSlopeHeight(a->getLocation(), a) + kMaxStepHeight)
				MotionTask::upLadder(*a);
			else
				MotionTask::downLadder(*a);

			return true;
		}
	}

	return false;
}


void pauseInterruptableMotions() {
	interruptableMotionsPaused = true;
}

void resumeInterruptableMotions() {
	interruptableMotionsPaused = false;
}

/* ===================================================================== *
   MotionTask list management functions
 * ===================================================================== */

//-----------------------------------------------------------------------
//	Initialize the motion task list

void initMotionTasks() {
	//  Simply call the default MotionTaskList constructor
	//new (g_vm->_mTaskList) MotionTaskList;
}

void saveMotionTasks(Native::OutSaveFile *outS) {
	debugC(2, kDebugSaveload, "Saving MotionTasks");

	outS->write("MOTN", 4);
	CHUNK_BEGIN;
	g_vm->_mTaskList->write(out);
	CHUNK_END;
}

void loadMotionTasks(Native::InSaveFile *in, int32 chunkSize) {
	debugC(2, kDebugSaveload, "Loading MotionTasks");

	//  If there is no saved data, simply call the default constructor
	if (chunkSize == 0) {
		//new (g_vm->_mTaskList) MotionTaskList;
		return;
	}

	//  Reconstruct g_vm->_mTaskList from archived data
	g_vm->_mTaskList->read(in);
}

//-----------------------------------------------------------------------
//	Cleanup the motion task list

void cleanupMotionTasks() {
	//  Simply call stackList's cleanup
	g_vm->_mTaskList->cleanup();
}

} // end of namespace Saga2
