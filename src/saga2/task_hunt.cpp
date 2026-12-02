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

#include "saga2/saga2.h"
#include "saga2/fta.h"
#include "saga2/cmisc.h"
#include "saga2/actor.h"
#include "saga2/task_internal.h"
#include "saga2/motion.h"
#include "saga2/band.h"
#include "saga2/sensor.h"
#include "saga2/tilemode.h"
#include "saga2/tile.h"

namespace Saga2 {

/* ===================================================================== *
   HuntTask member functions
 * ===================================================================== */

HuntTask::HuntTask(Native::InSaveFile *in, TaskID id) : Task(in, id) {
	//  Restore the flags
	_huntFlags = in->readByte();
	_subTask = nullptr;

	//  If the flags say we have a sub task, restore it too
	if (_huntFlags & (kHuntGoto| kHuntWander))
		_subTaskID = in->readSint16LE();
	else
		_subTaskID = NoTask;
}

//----------------------------------------------------------------------
//	Fixup the subtask pointers

void HuntTask::fixup( void ) {
	//	Let the base class fixup its pointers
	Task::fixup();

	if (_huntFlags & (kHuntGoto| kHuntWander))
		_subTask = getTaskAddress(_subTaskID);
	else
		_subTask = nullptr;
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

int32 HuntTask::archiveSize() const {
	int32       size = 0;

	size += Task::archiveSize() + sizeof(_huntFlags);
	if (_huntFlags & (kHuntGoto| kHuntWander)) size += sizeof(TaskID);

	return size;
}

void HuntTask::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Let the base class archive its data
	Task::write(out);

	//  Store the flags
	out->writeByte(_huntFlags);

	//  If the flags say we have a sub task, store it too
	if (_huntFlags & (kHuntGoto| kHuntWander))
		out->writeSint16LE(getTaskID(_subTask));
}

//----------------------------------------------------------------------

void HuntTask::abortTask() {
	if (_huntFlags & (kHuntWander| kHuntGoto)) {
		_subTask->abortTask();
		delete _subTask;
	}

	//  If we've reached the target call the atTargetabortTask() function
	if (atTarget()) atTargetabortTask();
}

//----------------------------------------------------------------------

TaskResult HuntTask::evaluate() {
	if (atTarget()) {
		//  If we've reached the target abort any sub tasks
		if (_huntFlags & kHuntWander)
			removeWanderTask();
		else if (_huntFlags & kHuntGoto)
			removeGotoTask();

		return atTargetEvaluate();
	} else
		//  If we haven't reached the target, we know we're not done
		return kTaskNotDone;
}

//----------------------------------------------------------------------

TaskResult HuntTask::update() {
	Actor       *a = _stack->getActor();

	if (a->_moveTask && a->_moveTask->isPrivledged()) return kTaskNotDone;

	//  Reevaluate the target
	evaluateTarget();

	//  Determine if we have reached the target
	if (atTarget()) {
		//  If we've reached the target abort any sub tasks
		if (_huntFlags & kHuntWander)
			removeWanderTask();
		else if (_huntFlags & kHuntGoto)
			removeGotoTask();

		return atTargetUpdate();
	}

	//  If we are going to a target, determine if the goto task
	//  is still valid.  If not, abort it.
	if ((_huntFlags & kHuntGoto)
	        &&  targetHasChanged((GotoTask *)_subTask))
		removeGotoTask();

	//  Determine if there is a goto subtask
	if (!(_huntFlags & kHuntGoto)) {
		GotoTask    *gotoResult;

		//  Try to set up a goto subtask
		if ((gotoResult = setupGoto()) != nullptr) {
			if (_huntFlags & kHuntWander) removeWanderTask();

			_subTask = gotoResult;
			_huntFlags |= kHuntGoto;
		} else {
			//  If we couldn't setup a goto task, setup a wander task
			if (!(_huntFlags & kHuntWander)) {
				if ((_subTask = new WanderTask(_stack)) != nullptr)
					_huntFlags |= kHuntWander;
			}
		}

}

//  If there is a subtask, update it
if ((_huntFlags & (kHuntGoto| kHuntWander)) && _subTask)
	_subTask->update();

//  If we're not at the target, we know the hunt task is not
//  done
return kTaskNotDone;

}

//----------------------------------------------------------------------

void HuntTask::removeWanderTask() {
	_subTask->abortTask();
	delete _subTask;
	_huntFlags &= ~kHuntWander;
}

//----------------------------------------------------------------------

void HuntTask::removeGotoTask() {
	_subTask->abortTask();
	delete _subTask;
	_subTask = nullptr;
	_huntFlags &= ~kHuntGoto;
}

/* ===================================================================== *
   HuntLocationTask member functions
 * ===================================================================== */

//----------------------------------------------------------------------
//	Constructor -- initial construction

HuntLocationTask::HuntLocationTask(TaskStack *ts, const Target &t) :
	HuntTask(ts),
	_currentTarget(Nowhere) {
	assert(t.size() <= sizeof(_targetMem));
	debugC(2, kDebugTasks, " - HuntLocationTask");
	//  Copy the target to the target buffer
	t.clone(_targetMem);
}

HuntLocationTask::HuntLocationTask(Native::InSaveFile *in, TaskID id) : HuntTask(in, id) {
	//  Restore the _currentTarget location
	_currentTarget.load(in);

	//  Restore the target
	readTarget(_targetMem, in);
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

int32 HuntLocationTask::archiveSize() const {
	return      HuntTask::archiveSize()
	            +   sizeof(_currentTarget)
	            +   targetArchiveSize(getTarget());
}

void HuntLocationTask::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Let the base class archive its data
	HuntTask::write(out);

	//  Store the current target location
	_currentTarget.write(out);

	//  Store the target
	writeTarget(getTarget(), out);
}

//----------------------------------------------------------------------

bool HuntLocationTask::targetHasChanged(GotoTask *gotoTarget) {
	//  Determine if the specified goto task is going to the current
	//  target.
	GotoLocationTask    *gotoLoc = (GotoLocationTask *)gotoTarget;
	return gotoLoc->getTarget() != _currentTarget;
}

//----------------------------------------------------------------------

GotoTask *HuntLocationTask::setupGoto() {
	//  If there is somewhere to go, setup a goto task, else return NULL
	return  _currentTarget != Nowhere
	        ?   new GotoLocationTask(_stack, _currentTarget)
	        :   nullptr;
}

//----------------------------------------------------------------------

TilePoint HuntLocationTask::currentTargetLoc() {
	return _currentTarget;
}

/* ===================================================================== *
   HuntToBeNearLocationTask member functions
 * ===================================================================== */

HuntToBeNearLocationTask::HuntToBeNearLocationTask(Native::InSaveFile *in, TaskID id) :
	HuntLocationTask(in, id) {
	debugC(3, kDebugSaveload, "... Loading HuntToBeNearLocationTask");

	//  Restore the range
	_range = in->readUint16LE();

	//  Restore the evaluation _counter
	_targetEvaluateCtr = in->readByte();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

int32 HuntToBeNearLocationTask::archiveSize() const {
	return      HuntLocationTask::archiveSize()
	            +   sizeof(_range)
	            +   sizeof(_targetEvaluateCtr);
}

void HuntToBeNearLocationTask::write(Native::MemoryWriteStreamDynamic *out) const {
	debugC(3, kDebugSaveload, "... Saving HuntToBeNearLocationTask");

	//  Let the base class archive its data
	HuntLocationTask::write(out);

	//  Store the range
	out->writeUint16LE(_range);

	//  Store the evaluation _counter
	out->writeByte(_targetEvaluateCtr);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of this task

int16 HuntToBeNearLocationTask::getType() const {
	return kHuntToBeNearLocationTask;
}

//----------------------------------------------------------------------
//	Determine if the specified task is equivalent to this task

bool HuntToBeNearLocationTask::operator == (const Task &t) const {
	if (t.getType() != kHuntToBeNearLocationTask) return false;

	const HuntToBeNearLocationTask *taskPtr = (const HuntToBeNearLocationTask *)&t;

	return      *getTarget() == *taskPtr->getTarget()
	            &&  _range == taskPtr->_range;
}

//----------------------------------------------------------------------

void HuntToBeNearLocationTask::evaluateTarget() {
	//  If its time to reevaluate the target, simply get the nearest
	//  target location from the LocationTarget
	if (_targetEvaluateCtr == 0) {
		Actor   *a = _stack->getActor();

		_currentTarget =
		    getTarget()->where(a->world(), a->getLocation());

		_targetEvaluateCtr = kTargetEvaluateRate;
	}
	_targetEvaluateCtr--;
}

//----------------------------------------------------------------------

bool HuntToBeNearLocationTask::atTarget() {
	TilePoint   _targetLoc = currentTargetLoc();

	//  Determine if we are within the specified range of the target
	return  _targetLoc != Nowhere
	        &&  _stack->getActor()->inRange(_targetLoc, _range);
}

//----------------------------------------------------------------------

void HuntToBeNearLocationTask::atTargetabortTask() {}

//----------------------------------------------------------------------

TaskResult HuntToBeNearLocationTask::atTargetEvaluate() {
	//  If we're at the target, we're done
	return kTaskSucceeded;
}

//----------------------------------------------------------------------

TaskResult HuntToBeNearLocationTask::atTargetUpdate() {
	//  If we're at the target, we're done
	return kTaskSucceeded;
}

/* ===================================================================== *
   HuntObjectTask member functions
 * ===================================================================== */

//----------------------------------------------------------------------
//	Constructor -- initial construction

HuntObjectTask::HuntObjectTask(TaskStack *ts, const ObjectTarget &ot) :
	HuntTask(ts),
	_currentTarget(nullptr) {
	assert(ot.size() <= sizeof(_targetMem));
	debugC(2, kDebugTasks, " - HuntObjectTask");
	//  Copy the target to the target buffer
	ot.clone(_targetMem);
}

HuntObjectTask::HuntObjectTask(Native::InSaveFile *in, TaskID id) : HuntTask(in, id) {
	//  Restore the current target ID
	ObjectID _currentTargetID = in->readUint16LE();

	//  Convert the ID to a GameObject pointer
	_currentTarget = _currentTargetID != Nothing
	                ?   GameObject::objectAddress(_currentTargetID)
	                :   nullptr;

	//  Reconstruct the object target
	readTarget(_targetMem, in);
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

int32 HuntObjectTask::archiveSize() const {
	return      HuntTask::archiveSize()
	            +   sizeof(ObjectID)
	            +   targetArchiveSize(getTarget());
}

void HuntObjectTask::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Let the base class archive its data
	HuntTask::write(out);

	//  Store the ID
	if (_currentTarget != nullptr)
		out->writeByte(_currentTarget->thisID());
	else
		out->writeByte(Nothing);

	//  Store the object target
	writeTarget(getTarget(), out);
}

//----------------------------------------------------------------------

bool HuntObjectTask::targetHasChanged(GotoTask *gotoTarget) {
	//  Determine if the specified goto task's destination is the
	//  current target object
	GotoObjectTask  *gotoObj = (GotoObjectTask *)gotoTarget;
	return gotoObj->getTarget() != _currentTarget;
}

//----------------------------------------------------------------------

GotoTask *HuntObjectTask::setupGoto() {
	//  If there is an object to goto, setup a GotoObjectTask, else
	//  return NULL
	return  _currentTarget
	        ?   new GotoObjectTask(_stack, _currentTarget)
	        :   nullptr;
}

//----------------------------------------------------------------------

TilePoint HuntObjectTask::currentTargetLoc() {
	//  If there is a current target object, return its locatio, else
	//  return Nowhere
	return _currentTarget ? _currentTarget->getLocation() : Nowhere;
}

/* ===================================================================== *
   HuntToBeNearObjectTask member functions
 * ===================================================================== */

HuntToBeNearObjectTask::HuntToBeNearObjectTask(Native::InSaveFile *in, TaskID id) :
	HuntObjectTask(in, id) {
	debugC(3, kDebugSaveload, "... Loading HuntToBeNearObjectTask");

	//  Restore the range
	_range = in->readUint16LE();

	//  Restore the evaluation _counter
	_targetEvaluateCtr = in->readByte();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

int32 HuntToBeNearObjectTask::archiveSize() const {
	return      HuntObjectTask::archiveSize()
	            +   sizeof(_range)
	            +   sizeof(_targetEvaluateCtr);
}

void HuntToBeNearObjectTask::write(Native::MemoryWriteStreamDynamic *out) const {
	debugC(3, kDebugSaveload, "... Saving HuntToBeNearObjectTask");

	//  Let the base class archive its data
	HuntObjectTask::write(out);

	//  Store the range
	out->writeUint16LE(_range);

	//  Store the evaluation _counter
	out->writeByte(_targetEvaluateCtr);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of this task

int16 HuntToBeNearObjectTask::getType() const {
	return kHuntToBeNearObjectTask;
}

//----------------------------------------------------------------------
//	Determine if the specified task is equivalent to this task

bool HuntToBeNearObjectTask::operator == (const Task &t) const {
	if (t.getType() != kHuntToBeNearObjectTask) return false;

	const HuntToBeNearObjectTask *taskPtr = (const HuntToBeNearObjectTask *)&t;

	return      *getTarget() == *taskPtr->getTarget()
	            &&  _range == taskPtr->_range;
}

//----------------------------------------------------------------------

void HuntToBeNearObjectTask::evaluateTarget() {
	//  Determine if it is time to reevaluate the target object
	if (_targetEvaluateCtr == 0) {
		Actor               *a = _stack->getActor();
		int16               i;
		GameObject          *objArray[16];
		int16               distArray[ARRAYSIZE(objArray)];
		TargetObjectArray   toa(
		    ARRAYSIZE(objArray),
		    objArray,
		    distArray);
		SenseInfo           info;

		//  Get an array of objects from the ObjectTarget
		getTarget()->object(a->world(), a->getLocation(), toa);

		//  Iterate through each object in the array and determine if
		//  there is a line of sight to that object
		for (i = 0; i < toa.objs; i++) {
			ObjectID    objID = objArray[i]->thisID();

			if (a->canSenseSpecificObject(
			            info,
			            kMaxSenseRange,
			            objID)
			        ||  a->canSenseSpecificObjectIndirectly(
			            info,
			            kMaxSenseRange,
			            objID)) {
				_currentTarget = objArray[i];
				break;
			}
		}

		_targetEvaluateCtr = kTargetEvaluateRate;
	}

	//  Decrement the target reevaluate _counter
	_targetEvaluateCtr--;
}

//----------------------------------------------------------------------

bool HuntToBeNearObjectTask::atTarget() {
	TilePoint   _targetLoc = currentTargetLoc();

	//  Determine if we are within the specified range of the current
	//  target
	return      _targetLoc != Nowhere
	            &&  _stack->getActor()->inRange(_targetLoc, _range);
}

//----------------------------------------------------------------------

void HuntToBeNearObjectTask::atTargetabortTask() {}

//----------------------------------------------------------------------

TaskResult HuntToBeNearObjectTask::atTargetEvaluate() {
	//  If we're at the target, we're done
	return kTaskSucceeded;
}

//----------------------------------------------------------------------

TaskResult HuntToBeNearObjectTask::atTargetUpdate() {
	//  If we're at the target, we're done
	return kTaskSucceeded;
}

/* ===================================================================== *
   HuntToPossessTask member functions
 * ===================================================================== */

//  Hunt to possess in not fully implemented yet

HuntToPossessTask::HuntToPossessTask(Native::InSaveFile *in, TaskID id) : HuntObjectTask(in, id) {
	debugC(3, kDebugSaveload, "... Loading HuntToPossessTask");

	//  Restore evaluation _counter
	_targetEvaluateCtr = in->readByte();

	//  Restore grab flag
	_grabFlag = in->readUint16LE();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

int32 HuntToPossessTask::archiveSize() const {
	return      HuntObjectTask::archiveSize()
	            +   sizeof(_targetEvaluateCtr)
	            +   sizeof(_grabFlag);
}

void HuntToPossessTask::write(Native::MemoryWriteStreamDynamic *out) const {
	debugC(3, kDebugSaveload, "... Saving HuntToPossessTask");

	//  Let the base class archive its data
	HuntObjectTask::write(out);

	//  Store the evaluation _counter
	out->writeByte(_targetEvaluateCtr);

	//  Store the grab flag
	out->writeUint16LE(_grabFlag);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of this task

int16 HuntToPossessTask::getType() const {
	return kHuntToPossessTask;
}

//----------------------------------------------------------------------
//	Determine if the specified task is equivalent to this task

bool HuntToPossessTask::operator == (const Task &t) const {
	if (t.getType() != kHuntToPossessTask) return false;

	const HuntToPossessTask *taskPtr = (const HuntToPossessTask *)&t;

	return *getTarget() == *taskPtr->getTarget();
}

//----------------------------------------------------------------------

void HuntToPossessTask::evaluateTarget() {
	//  Determine if it is time to reevaluate the target object
	if (_targetEvaluateCtr == 0) {
		Actor               *a = _stack->getActor();
		int16               i;
		GameObject          *objArray[16];
		int16               distArray[ARRAYSIZE(objArray)];
		TargetObjectArray   toa(
		    ARRAYSIZE(objArray),
		    objArray,
		    distArray);
		SenseInfo           info;

		//  Get an array of objects from the ObjectTarget
		getTarget()->object(a->world(), a->getLocation(), toa);

		//  Iterate through each object in the array and determine if
		//  there is a line of sight to that object
		for (i = 0; i < toa.objs; i++) {
			ObjectID    objID = objArray[i]->thisID();

			if (a->canSenseSpecificObject(
			            info,
			            kMaxSenseRange,
			            objID)
			        ||  a->canSenseSpecificObjectIndirectly(
			            info,
			            kMaxSenseRange,
			            objID)) {
				_currentTarget = objArray[i];
				break;
			}
		}

		_targetEvaluateCtr = kTargetEvaluateRate;
	}

	//  Decrement the target reevaluate _counter
	_targetEvaluateCtr--;
}

//----------------------------------------------------------------------

bool HuntToPossessTask::atTarget() {
	Actor   *a = _stack->getActor();

	return  _currentTarget
	        && (a->inReach(_currentTarget->getLocation())
	            || (_grabFlag
	                &&  a->isContaining(_currentTarget)));
}

//----------------------------------------------------------------------

void HuntToPossessTask::atTargetabortTask() {}

//----------------------------------------------------------------------

TaskResult HuntToPossessTask::atTargetEvaluate() {
	if (_currentTarget && _stack->getActor()->isContaining(_currentTarget))
		return kTaskSucceeded;

	return kTaskNotDone;
}

//----------------------------------------------------------------------

TaskResult HuntToPossessTask::atTargetUpdate() {
	//  Hunt to possess in not implemented yet
	return kTaskNotDone;
}

/* ===================================================================== *
   HuntActorTask member functions
 * ===================================================================== */

//----------------------------------------------------------------------
//	Constructor -- initial construction

HuntActorTask::HuntActorTask(
    TaskStack           *ts,
    const ActorTarget   &at,
    bool                trackFlag) :
	HuntTask(ts),
	_flags(trackFlag ? kTrack : 0),
	_currentTarget(nullptr) {
	assert(at.size() <= sizeof(_targetMem));
	debugC(2, kDebugTasks, " - HuntActorTask");
	//  Copy the target to the target buffer
	at.clone(_targetMem);
}

HuntActorTask::HuntActorTask(Native::InSaveFile *in, TaskID id) : HuntTask(in, id) {
	//  Restore the flags
	_flags = in->readByte();

	//  Restore the current target ID
	ObjectID _currentTargetID = in->readUint16LE();

	//  Convert the ID to a GameObject pointer
	_currentTarget = _currentTargetID != Nothing
	                ? (Actor *)GameObject::objectAddress(_currentTargetID)
	                :   nullptr;

	//  Reconstruct the object target
	readTarget(_targetMem, in);
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

int32 HuntActorTask::archiveSize() const {
	return      HuntTask::archiveSize()
	            +   sizeof(_flags)
	            +   sizeof(ObjectID)
	            +   targetArchiveSize(getTarget());
}

void HuntActorTask::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Let the base class archive its data
	HuntTask::write(out);

	//  Store the flags
	out->writeByte(_flags);

	//  Store the ID
	if (_currentTarget != nullptr)
		out->writeUint16LE(_currentTarget->thisID());
	else
		out->writeUint16LE(Nothing);

	//  Store the object target
	writeTarget(getTarget(), out);
}

//----------------------------------------------------------------------

bool HuntActorTask::targetHasChanged(GotoTask *gotoTarget) {
	//  Determine if the specified goto task's destination is the
	//  current target actor
	GotoActorTask   *gotoActor = (GotoActorTask *)gotoTarget;
	return gotoActor->getTarget() != _currentTarget;
}

//----------------------------------------------------------------------

GotoTask *HuntActorTask::setupGoto() {
	//  If there is an actor to goto, setup a GotoActorTask, else
	//  return NULL
	/*  return  _currentTarget
	            ?   new GotoActorTask( stack, _currentTarget, flags & kTrack )
	            :   NULL;
	*/
	if (_currentTarget != nullptr) {
		return new GotoActorTask(
		           _stack,
		           _currentTarget,
		           _flags & kTrack);
	}

	return nullptr;
}

//----------------------------------------------------------------------

TilePoint HuntActorTask::currentTargetLoc() {
	//  If there is a current target actor, return its location, else
	//  return Nowhere
	return _currentTarget ? _currentTarget->getLocation() : Nowhere;
}

/* ===================================================================== *
   HuntToBeNearActorTask member functions
 * ===================================================================== */

HuntToBeNearActorTask::HuntToBeNearActorTask(Native::InSaveFile *in, TaskID id) :
	HuntActorTask(in, id) {
	debugC(3, kDebugSaveload, "... Loading HuntToBeNearActorTask");

	//  Get the _goAway task ID
	_goAwayID = in->readSint16LE();
	_goAway = nullptr;

	//  Restore the range
	_range = in->readUint16LE();

	//  Restore the evaluation _counter
	_targetEvaluateCtr = in->readByte();
}

//----------------------------------------------------------------------
//	Fixup the subtask pointers

void HuntToBeNearActorTask::fixup() {
		//	Let the base class fixup its pointers
	HuntActorTask::fixup();

	//  Convert the task ID to a task pointer
	_goAway = _goAwayID != NoTask
	         ? (GoAwayFromObjectTask *)getTaskAddress(_goAwayID)
	         :   nullptr;
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

int32 HuntToBeNearActorTask::archiveSize() const {
	return      HuntActorTask::archiveSize()
	            +   sizeof(TaskID)               //  _goAway ID
	            +   sizeof(_range)
	            +   sizeof(_targetEvaluateCtr);
}

void HuntToBeNearActorTask::write(Native::MemoryWriteStreamDynamic *out) const {
	debugC(3, kDebugSaveload, "... Saving HuntToBeNearActorTask");

	//  Let the base class archive its data
	HuntActorTask::write(out);

	//  Store the task ID
	if (_goAway != nullptr)
		out->writeSint16LE(getTaskID(_goAway));
	else
		out->writeSint16LE(NoTask);

	//  Store the range
	out->writeUint16LE(_range);

	//  Store the evaluation _counter
	out->writeByte(_targetEvaluateCtr);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of this task

int16 HuntToBeNearActorTask::getType() const {
	return kHuntToBeNearActorTask;
}

//----------------------------------------------------------------------
//	Determine if the specified task is equivalent to this task

bool HuntToBeNearActorTask::operator == (const Task &t) const {
	if (t.getType() != kHuntToBeNearActorTask) return false;

	const HuntToBeNearActorTask *taskPtr = (const HuntToBeNearActorTask *)&t;

	return      *getTarget() == *taskPtr->getTarget()
	            &&  tracking() ? taskPtr->tracking() : !taskPtr->tracking()
	            &&  _range == taskPtr->_range;
}

//----------------------------------------------------------------------

void HuntToBeNearActorTask::evaluateTarget() {
	//  Determine if its time to reevaluate the current target actor
	if (_targetEvaluateCtr == 0) {
		Actor               *a = _stack->getActor();
		int16               i;
		Actor               *_actorArray[16];
		int16               distArray[ARRAYSIZE(_actorArray)];
		TargetActorArray    taa(
		    ARRAYSIZE(_actorArray),
		    _actorArray,
		    distArray);
		SenseInfo           info;

		//  Get an array of actor pointers from the ActorTarget
		getTarget()->actor(a->world(), a->getLocation(), taa);

		//  Iterate through each actor in the array and determine if
		//  there is a line of sight to that actor
		for (i = 0; i < taa.actors; i++) {
			if (tracking()
			        ||  a->canSenseSpecificActor(
			            info,
			            kMaxSenseRange,
			            _actorArray[i])
			        ||  a->canSenseSpecificActorIndirectly(
			            info,
			            kMaxSenseRange,
			            _actorArray[i])) {
				if (_currentTarget != _actorArray[i]) {
					if (atTarget()) atTargetabortTask();
					_currentTarget = _actorArray[i];
				}

				break;
			}
		}

		_targetEvaluateCtr = kTargetEvaluateRate;
	}

	//  Decrement the target reevaluation _counter.
	_targetEvaluateCtr--;
}

//----------------------------------------------------------------------

bool HuntToBeNearActorTask::atTarget() {
	TilePoint   targetLoc = currentTargetLoc();

	//  Determine if we're within the specified range of the current
	//  target actor
	if (targetLoc != Nowhere
	        &&  _stack->getActor()->inRange(targetLoc, _range))
		return true;
	else {
		if (_goAway != nullptr) {
			_goAway->abortTask();
			delete _goAway;
			_goAway = nullptr;
		}

		return false;
	}
}

//----------------------------------------------------------------------

void HuntToBeNearActorTask::atTargetabortTask() {
	if (_goAway != nullptr) {
		_goAway->abortTask();
		delete _goAway;
		_goAway = nullptr;
	}
}

//----------------------------------------------------------------------

TaskResult HuntToBeNearActorTask::atTargetEvaluate() {
	TilePoint   _targetLoc = currentTargetLoc();

	//  If we're not TOO close, we're done
	if (_stack->getActor()->inRange(_targetLoc, kTooClose))
		return kTaskNotDone;

	if (_goAway != nullptr) {
		_goAway->abortTask();
		delete _goAway;
		_goAway = nullptr;
	}

	return kTaskSucceeded;
}

//----------------------------------------------------------------------

TaskResult HuntToBeNearActorTask::atTargetUpdate() {
	Actor       *a = _stack->getActor();
	TilePoint   _targetLoc = currentTargetLoc();

	//  Determine if we're TOO close
	if (a->inRange(_targetLoc, kTooClose)) {
		//  Setup a go away task if necessary and update it
		if (_goAway == nullptr) {
			_goAway = new GoAwayFromObjectTask(_stack, _currentTarget);
			if (_goAway != nullptr) _goAway->update();
		} else
			_goAway->update();

		return kTaskNotDone;
	}

	//  Delete the go away task if it exists
	if (_goAway != nullptr) {
		_goAway->abortTask();
		delete _goAway;
		_goAway = nullptr;
	}

	return kTaskSucceeded;
}

/* ===================================================================== *
   HuntToKillTask member functions
 * ===================================================================== */

//----------------------------------------------------------------------
//	Constructor -- initial construction

HuntToKillTask::HuntToKillTask(
    TaskStack           *ts,
    const ActorTarget   &at,
    bool                trackFlag) :
	HuntActorTask(ts, at, trackFlag),
	_targetEvaluateCtr(0),
	_specialAttackCtr(10),
	_flags(kEvalWeapon) {
	debugC(2, kDebugTasks, " - HuntToKillTask");
	Actor       *a = _stack->getActor();

	if (isActor(a->_currentTarget))
		_currentTarget = (Actor *)a->_currentTarget;

	a->setFightStance(true);
}

HuntToKillTask::HuntToKillTask(Native::InSaveFile *in, TaskID id) : HuntActorTask(in, id) {
	debugC(3, kDebugSaveload, "... Loading HuntToKillTask");

	//  Restore the evaluation _counter
	_targetEvaluateCtr = in->readByte();
	_specialAttackCtr = in->readByte();
	_flags = in->readByte();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

int32 HuntToKillTask::archiveSize() const {
	return      HuntActorTask::archiveSize()
	            +   sizeof(_targetEvaluateCtr)
	            +   sizeof(_specialAttackCtr)
	            +   sizeof(_flags);
}

void HuntToKillTask::write(Native::MemoryWriteStreamDynamic *out) const {
	debugC(3, kDebugSaveload, "... Saving HuntToKillTask");

	//  Let the base class archive its data
	HuntActorTask::write(out);

	//  Store the evaluation _counter
	out->writeByte(_targetEvaluateCtr);
	out->writeByte(_specialAttackCtr);
	out->writeByte(_flags);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of this task

int16 HuntToKillTask::getType() const {
	return kHuntToKillTask;
}

//----------------------------------------------------------------------
//	Determine if the specified task is equivalent to this task

bool HuntToKillTask::operator == (const Task &t) const {
	if (t.getType() != kHuntToKillTask) return false;

	const HuntToKillTask *taskPtr = (const HuntToKillTask *)&t;

	return      *getTarget() == *taskPtr->getTarget()
	            &&  tracking() ? taskPtr->tracking() : !taskPtr->tracking();
}

//----------------------------------------------------------------------

void HuntToKillTask::abortTask() {
	HuntActorTask::abortTask();

	Actor       *a = _stack->getActor();

	a->_flags &= ~Actor::kAFSpecialAttack;

	a->setFightStance(false);
}

//----------------------------------------------------------------------

TaskResult HuntToKillTask::update() {
	if (_specialAttackCtr == 0) {
		_stack->getActor()->_flags |= Actor::kAFSpecialAttack;
		//  A little hack to make monsters with 99 spellcraft cast spells more often
		if (_stack->getActor()->getStats()->spellcraft >= 99)
			_specialAttackCtr = 3;
		else _specialAttackCtr = 10;
	} else
		_specialAttackCtr--;

	return HuntActorTask::update();
}

//----------------------------------------------------------------------

static int16 combatTargetScore(Actor *target, int16 distance, int behavior) {
	switch (behavior) {
	case kBehaviorCowardly:
		return closenessScore(distance) * 16 / target->defenseScore();
	case kBehaviorBerserk:
		return closenessScore(distance) * target->offenseScore();
	case kBehaviorSmart:
		return closenessScore(distance) * target->offenseScore() / target->defenseScore();
	default:
		return 0;
	}
}

static Actor *selectCombatTarget(Actor *actor, const TargetActorArray &targets,
                                 int behavior, bool tracking) {
	if (behavior != kBehaviorHungry && behavior != kBehaviorCowardly &&
	    behavior != kBehaviorBerserk && behavior != kBehaviorSmart)
		return nullptr;

	Actor *bestTarget = nullptr;
	int16 bestScore = 0;
	SenseInfo info;
	for (int i = 0; i < targets.actors; ++i) {
		Actor *candidate = targets.actorArray[i];
		if (candidate->isDead())
			continue;
		if (!tracking && !actor->canSenseSpecificActor(info, kMaxSenseRange, candidate) &&
		    !actor->canSenseSpecificActorIndirectly(info, kMaxSenseRange, candidate))
			continue;
		if (behavior == kBehaviorHungry)
			return candidate;

		int16 score = combatTargetScore(candidate, targets.distArray[i], behavior);
		if (score > bestScore || bestTarget == nullptr) {
			bestScore = score;
			bestTarget = candidate;
		}
	}
	return bestTarget;
}

void HuntToKillTask::evaluateTarget() {
	Actor               *a = _stack->getActor();

	if (_flags & kEvalWeapon && a->isInterruptable()) {
		evaluateWeapon();
		_flags &= ~kEvalWeapon;
	}


	//  Determine if its time to reevaluate the current target actor
	if (_targetEvaluateCtr == 0
	        || (_currentTarget != nullptr
	            &&  _currentTarget->isDead())) {
		Actor               *bestTarget = nullptr;
		ActorProto          *proto = (ActorProto *)a->proto();
		Actor               *_actorArray[16];
		int16               distArray[ARRAYSIZE(_actorArray)];
		TargetActorArray    taa(
		    ARRAYSIZE(_actorArray),
		    _actorArray,
		    distArray);

		//  Get an array of actor pointers from the ActorTarget
		getTarget()->actor(a->world(), a->getLocation(), taa);

		bestTarget = selectCombatTarget(a, taa, proto->combatBehavior, tracking());

		if (bestTarget != _currentTarget) {
			//  If the current target has changed, abort any
			//  action currently taking place
			if (atTarget()) atTargetabortTask();
			_currentTarget = bestTarget;
			a->_currentTarget = _currentTarget;
		}

		_flags |= kEvalWeapon;

		_targetEvaluateCtr = kTargetEvaluateRate;
	}

	//  Decrement the target reevaluation _counter
	_targetEvaluateCtr--;
}

//----------------------------------------------------------------------

bool HuntToKillTask::atTarget() {
	//  Determine if we're in attack range of the current target
	return      _currentTarget != nullptr
	            &&  _stack->getActor()->inAttackRange(
	                _currentTarget->getLocation());
}

//----------------------------------------------------------------------

void HuntToKillTask::atTargetabortTask() {
	//  If the task is aborted while at the target actor, abort any
	//  attack currently taking place
	_stack->getActor()->stopAttack(_currentTarget);
}

//----------------------------------------------------------------------

TaskResult HuntToKillTask::atTargetEvaluate() {
	//  This task is never done and must be aborted manually
	return kTaskNotDone;
}

//----------------------------------------------------------------------

TaskResult HuntToKillTask::atTargetUpdate() {
	assert(isActor(_currentTarget));

	Actor   *a = _stack->getActor();

	//  If we're ready to attack, attack
	if (a->isInterruptable() && g_vm->_rnd->getRandomNumber(7) == 0) {
		a->attack(_currentTarget);
		_flags |= kEvalWeapon;
	}

	return kTaskNotDone;
}

//----------------------------------------------------------------------

void HuntToKillTask::evaluateWeapon() {
	Actor               *a = _stack->getActor();
	ObjectID            actorID = a->thisID();
	GameObject          *obj,
	                    *bestWeapon,
	                    *currentWeapon;
	int                 bestWeaponRating;
	ContainerIterator   iter(a);

	bestWeapon = nullptr;
	bestWeaponRating = 0;
	currentWeapon = a->offensiveObject();
	//  If the current offensive object is the actor himself then there
	//  is no current weapon.
	if (currentWeapon == a) currentWeapon = nullptr;

	if (!isAutoWeaponSet() && isPlayerActor(a)) {
		WeaponProto     *weaponProto =  currentWeapon != nullptr
		                                ? (WeaponProto *)currentWeapon->proto()
		                                :   nullptr;

		if (_currentTarget == nullptr) {
			warning("%s: _currentTarget = NULL (return)", a->originalName());
			return;
		}

		if (currentWeapon == nullptr
		        ||      weaponProto->weaponRating(
		            a->thisID(),
		            actorID,
		            _currentTarget->thisID())
		        !=  0)
			return;
	}

	while (iter.next(&obj) != Nothing) {
		ProtoObj        *proto = obj->proto();
		uint16          cSet = proto->containmentSet();

		//  Simply use all armor objects
		if (!isPlayerActor(a) && (cSet & ProtoObj::kIsArmor)) {
			if (proto->useSlotAvailable(obj, a))
				obj->use(actorID);
			continue;
		}

		if (cSet & ProtoObj::kIsWeapon) {
			WeaponProto     *weaponProto = (WeaponProto *)proto;
			int             weaponRating;

			if (_currentTarget) {
				warning("%s: _currentTarget = NULL (weaponRating = 0)", a->originalName());
				weaponRating =  weaponProto->weaponRating(obj->thisID(),
				                                          actorID,
				                                          _currentTarget->thisID());
			} else
				weaponRating = 0;

			//  a rating of zero means this weapon is useless
			if (weaponRating == 0) continue;

			if (obj == currentWeapon)
				weaponRating += kCurrentWeaponBonus;

			if (weaponRating > bestWeaponRating) {
				bestWeaponRating = weaponRating;
				bestWeapon = obj;
			}
		}
	}

	if (bestWeapon != nullptr) {
		if (bestWeapon != currentWeapon)
			bestWeapon->use(actorID);
	}
	//  If there is no useful best weapon and the actor is currently
	//  wielding a weapon, un-wield the weapon
	else if (currentWeapon != nullptr)
		currentWeapon->use(actorID);
}

/* ===================================================================== *
   HuntToGiveTask member functions
 * ===================================================================== */

//	Hunt to give is not implemented yet

HuntToGiveTask::HuntToGiveTask(Native::InSaveFile *in, TaskID id) : HuntActorTask(in, id) {
	debugC(3, kDebugSaveload, "... Loading HuntToGiveTask");

	//  Get the object ID
	ObjectID objToGiveID = in->readUint16LE();

	//  Convert the object ID to a pointer
	_objToGive = objToGiveID != Nothing
	            ?   GameObject::objectAddress(objToGiveID)
	            :   nullptr;
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

int32 HuntToGiveTask::archiveSize() const {
	return      HuntActorTask::archiveSize()
	            +   sizeof(ObjectID);                //  _objToGive ID
}

void HuntToGiveTask::write(Native::MemoryWriteStreamDynamic *out) const {
	debugC(3, kDebugSaveload, "... Saving HuntToGiveTask");

	//  Let base class archive its data
	HuntActorTask::write(out);

	//  Store the ID
	if (_objToGive != nullptr)
		out->writeUint16LE(_objToGive->thisID());
	else
		out->writeUint16LE(Nothing);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of this task

int16 HuntToGiveTask::getType() const {
	return kHuntToGiveTask;
}

//----------------------------------------------------------------------
//	Determine if the specified task is equivalent to this task

bool HuntToGiveTask::operator == (const Task &t) const {
	if (t.getType() != kHuntToGiveTask) return false;

	const HuntToGiveTask *taskPtr = (const HuntToGiveTask *)&t;

	return      *getTarget() == *taskPtr->getTarget()
	            &&  tracking() ? taskPtr->tracking() : !taskPtr->tracking()
	            &&  _objToGive == taskPtr->_objToGive;
}

//----------------------------------------------------------------------

void HuntToGiveTask::evaluateTarget() {}

//----------------------------------------------------------------------

bool HuntToGiveTask::atTarget() {
	return false;
}

//----------------------------------------------------------------------

void HuntToGiveTask::atTargetabortTask() {}

//----------------------------------------------------------------------

TaskResult HuntToGiveTask::atTargetEvaluate() {
	return kTaskNotDone;
}

//----------------------------------------------------------------------

TaskResult HuntToGiveTask::atTargetUpdate() {
	return kTaskNotDone;
}

} // namespace Saga2
