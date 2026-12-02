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

#include "platform/runtime.h"

#include "saga2/saga2.h"
#include "saga2/fta.h"
#include "saga2/script.h"
#include "saga2/code.h"
#include "saga2/tile.h"
#include "saga2/mission.h"
#include "saga2/hresmgr.h"
#include "saga2/saveload.h"
#include "saga2/actor.h"

namespace Saga2 {
extern hResContext *scriptRes;
extern int16 extendedThreadLevel;
constexpr int initialStackFrameSize = 10;
/* ============================================================================ *
							ThreadList class
 * ============================================================================ */

class ThreadList {
	enum { kNumThreads = 25 };

	Thread *_list[kNumThreads];

	public:
	//  Constructor
	ThreadList() {
		for (uint i = 0; i < kNumThreads; i++)
			_list[i] = nullptr;
	}

	void read(Native::InSaveFile *in);

	//  Return the number of bytes needed to archive this thread list
	//  in an archive buffer
	int32 archiveSize();

	void write(Native::MemoryWriteStreamDynamic *out);

	//  Cleanup the active threads
	void cleanup();

	//  Place a thread back into the inactive list
	void deleteThread(Thread *p);

	void newThread(Thread *p, ThreadID id);

	void newThread(Thread *p);

	//  Return the specified thread's ID
	ThreadID getThreadID(Thread *thread) {
		for (uint i = 0; i < kNumThreads; i++) {
			if (_list[i] == thread)
				return i;
		}

		error("Unknown thread address: %p", (void *)thread);
	}

	//  Return a pointer to a thread, given an ID
	Thread *getThreadAddress(ThreadID id) { return _list[id]; }

	//  Return a pointer to the first active thread
	Thread *first();

	Thread *next(Thread *thread);
};

void ThreadList::read(Native::InSaveFile *in) {
	int16 threadCount;

	//  Get the count of threads and increment the buffer pointer
	threadCount = in->readSint16LE();
	debugC(3, kDebugSaveload, "... threadCount = %d", threadCount);

	//  Iterate through the archive data, reconstructing the Threads
	for (int i = 0; i < threadCount; i++) {
		debugC(3, kDebugSaveload, "Saving Thread %d", i);
		ThreadID id;

		//  Retrieve the Thread's id number
		id = in->readSint16LE();
		debugC(4, kDebugSaveload, "...... id = %d", id);

		new Thread(in, id);
	}
}

int32 ThreadList::archiveSize() {
	int32 size = sizeof(int16);

	for (uint i = 0; i < kNumThreads; i++) {
		if (_list[i])
			size += sizeof(ThreadID) + _list[i]->archiveSize();
	}

	return size;
}

void ThreadList::write(Native::MemoryWriteStreamDynamic *out) {
	int16 threadCount = 0;
	Thread *th;

	//  Count the active threads
	for (th = first(); th; th = next(th))
		threadCount++;

	//  Store the thread count in the archive buffer
	out->writeSint16LE(threadCount);
	debugC(3, kDebugSaveload, "... threadCount = %d", threadCount);

	//  Iterate through the threads, archiving each
	for (th = first(); th; th = next(th)) {
		debugC(3, kDebugSaveload, "Loading ThreadID %d", getThreadID(th));
		//  Store the Thread's id number
		out->writeSint16LE(getThreadID(th));

		th->write(out);
	}
}

//-------------------------------------------------------------------
//	Cleanup the active threads

void ThreadList::cleanup() {
	for (uint i = 0; i < kNumThreads; i++) {
		delete _list[i];
		_list[i] = nullptr;
	}
}

//-------------------------------------------------------------------
//	Place a thread back into the inactive list

void ThreadList::deleteThread(Thread *p) {
	for (uint i = 0; i < kNumThreads; i++) {
		if (_list[i] == p) {
			_list[i] = nullptr;
		}
	}
}

void ThreadList::newThread(Thread *p, ThreadID id) {
	if (_list[id])
		error("Thread %d already exists", id);

	_list[id] = p;
}

void ThreadList::newThread(Thread *p) {
	for (uint i = 0; i < kNumThreads; i++) {
		if (!_list[i]) {
			_list[i] = p;
			return;
		}
	}

	error("ThreadList::newThread(): Too many threads");
}

//-------------------------------------------------------------------
//	Return a pointer to the first active thread

Thread *ThreadList::first() {
	for (uint i = 0; i < kNumThreads; i++)
		if (_list[i])
			return _list[i];

	return nullptr;
}

Thread *ThreadList::next(Thread *thread) {
	auto current = std::find(std::begin(_list), std::end(_list), thread);
	if (current == std::end(_list))
		return nullptr;
	auto next =
		std::find_if(current + 1, std::end(_list), [](Thread *entry) { return entry != nullptr; });
	return next == std::end(_list) ? nullptr : *next;
}

/* ===================================================================== *
   Global thread list instantiation
 * ===================================================================== */

//	The thread list is instantiated like this in order to keep the
//	constructor from being called until it is explicitly called with
//	the overloaded new operator.

static uint8 threadListBuffer[sizeof(ThreadList)];
static ThreadList &threadList = *((ThreadList *)threadListBuffer);

/* ============================================================================ *
					 ThreadList management functions
 * ============================================================================ */

//-------------------------------------------------------------------
//	Initialize the SAGA thread list

void initSAGAThreads() {
	//  Simply call the Thread List default constructor
}

void saveSAGAThreads(Native::OutSaveFile *outS) {
	debugC(2, kDebugSaveload, "Saving SAGA Threads");

	outS->write("SAGA", 4);
	CHUNK_BEGIN;
	threadList.write(out);
	CHUNK_END;
}

void loadSAGAThreads(Native::InSaveFile *in, int32 chunkSize) {
	debugC(2, kDebugSaveload, "Loading SAGA Threads");

	if (chunkSize == 0) {
		return;
	}

	//  Reconstruct stackList from archived data
	threadList.read(in);
}

//-------------------------------------------------------------------
//	Dispose of the active SAGA threads

void cleanupSAGAThreads() {
	//  Simply call the ThreadList cleanup() function
	threadList.cleanup();
}

//-------------------------------------------------------------------
//	Dispose of an active SAGA thread

void deleteThread(Thread *thread) { threadList.deleteThread(thread); }

void newThread(Thread *p, ThreadID id) { threadList.newThread(p, id); }

void newThread(Thread *thread) { threadList.newThread(thread); }

//-------------------------------------------------------------------
//	Return the ID of the specified SAGA thread

ThreadID getThreadID(Thread *thread) { return threadList.getThreadID(thread); }

//-------------------------------------------------------------------
//	Return a pointer to a SAGA thread, given a thread ID

Thread *getThreadAddress(ThreadID id) { return threadList.getThreadAddress(id); }

/* ============================================================================ *
						   Thread member functions
 * ============================================================================ */

//-----------------------------------------------------------------------
//	Thread constructor

Thread::Thread(uint16 segNum, uint16 segOff, scriptCallFrame &args) {
	_codeSeg = scriptRes->loadIndexResource(segNum, "saga code segment");

	//  initialize the thread
	_stackSize = kStackSize;
	_flags = 0;
	_returnVal = 0;
	_programCounter.segment = segNum;
	_programCounter.offset = segOff;
	_threadArgs = args;
	_stackBase = (byte *)malloc(_stackSize);
	_stackPtr = _stackBase + _stackSize - initialStackFrameSize;
	((uint16 *)_stackPtr)[0] = 0; // 0 args
	((uint16 *)_stackPtr)[1] = 0; // dummy return address
	((uint16 *)_stackPtr)[2] = 0; // dummy return address
	_framePtr = _stackSize;
	_valid = true;

	if ((_codeSeg)[_programCounter.offset] != kOpEnter) {
		// warning("SAGA failure: Invalid script entry point (export=%d) [segment=%d:%d]\n",
		// lastExport, segNum, segOff);
		_valid = false;
	}

	newThread(this);
}

Thread::Thread(Native::SeekableReadStream *stream, ThreadID id) {
	int16 stackOffset;

	_programCounter.segment = stream->readUint16LE();
	_programCounter.offset = stream->readUint16LE();

	_stackSize = stream->readSint16LE();
	_flags = stream->readSint16LE();
	_framePtr = stream->readSint16LE();
	_returnVal = stream->readSint16LE();

	_waitAlarm.read(stream);

	stackOffset = stream->readSint16LE();

	debugC(4, kDebugSaveload, "...... _stackSize = %d", _stackSize);
	debugC(4, kDebugSaveload, "...... flags = %d", _flags);
	debugC(4, kDebugSaveload, "...... _framePtr = %d", _framePtr);
	debugC(4, kDebugSaveload, "...... _returnVal = %d", _returnVal);
	debugC(4, kDebugSaveload, "...... stackOffset = %d", stackOffset);

	_codeSeg = scriptRes->loadIndexResource(_programCounter.segment, "saga code segment");

	_stackBase = (byte *)malloc(_stackSize);
	_stackPtr = _stackBase + _stackSize - stackOffset;

	stream->read(_stackPtr, stackOffset);

	newThread(this, id);
}

//-----------------------------------------------------------------------
//	Thread destructor

Thread::~Thread() {
	//  Clear extended bit if it was set
	clearExtended();

	//  Free the thread's code segment
	// RUnlockHandle((RHANDLE)_codeSeg);

	//  Deallocate the thread stack
	free(_stackBase);

	deleteThread(this);
}

//-----------------------------------------------------------------------
//	Return the number of bytes need to archive this thread in an arhive
//	buffer

int32 Thread::archiveSize() {
	return sizeof(_programCounter) + sizeof(_stackSize) + sizeof(_flags) + sizeof(_framePtr) +
		   sizeof(_returnVal) + sizeof(_waitAlarm) + sizeof(int16) //  stack offset
		   + (_stackBase + _stackSize) - _stackPtr;
}

void Thread::write(Native::MemoryWriteStreamDynamic *out) {
	int16 stackOffset;

	out->writeUint16LE(_programCounter.segment);
	out->writeUint16LE(_programCounter.offset);

	out->writeSint16LE(_stackSize);
	out->writeSint16LE(_flags);
	out->writeSint16LE(_framePtr);
	out->writeSint16LE(_returnVal);

	_waitAlarm.write(out);

	warning("STUB: Thread::write: Pointer arithmetic");
	stackOffset = (_stackBase + _stackSize) - _stackPtr;
	out->writeSint16LE(stackOffset);

	out->write(_stackPtr, stackOffset);

	debugC(4, kDebugSaveload, "...... _stackSize = %d", _stackSize);
	debugC(4, kDebugSaveload, "...... flags = %d", _flags);
	debugC(4, kDebugSaveload, "...... _framePtr = %d", _framePtr);
	debugC(4, kDebugSaveload, "...... _returnVal = %d", _returnVal);
	debugC(4, kDebugSaveload, "...... stackOffset = %d", stackOffset);
}

//-----------------------------------------------------------------------
//	Thread dispatcher

void Thread::wakeIfReady() {
	if (!(_flags & kTFWaiting))
		return;
	switch (_waitType) {

	case kWaitDelay:

		//  Wake up the thread!

		if (_waitAlarm.check())
			_flags &= ~kTFWaiting;
		break;

	case kWaitFrameDelay:

		if (_waitFrameAlarm.check())
			_flags &= ~kTFWaiting;
		break;

	case kWaitTagSemaphore:
		if (_waitParam->isExclusive() == false) {
			_flags &= ~kTFWaiting;
			_waitParam->setExclusive(true);
		}
		break;
	default:
		break;
	}
}

static void logThreadCounts() {
	Thread *th;

	int numThreads = 0, numExecute = 0, numWaitDelay = 0, numWaitFrames = 0, numWaitSemi = 0,
		numWaitOther = 0;

	for (th = threadList.first(); th; th = threadList.next(th)) {
		if (th->_flags & Thread::kTFWaiting) {
			switch (th->_waitType) {

			case Thread::kWaitDelay:
				numWaitDelay++;
				break;
			case Thread::kWaitFrameDelay:
				numWaitFrames++;
				break;
			case Thread::kWaitTagSemaphore:
				numWaitSemi++;
				break;
			default:
				numWaitOther++;
				break;
			}
		} else
			numExecute++;
		numThreads++;
	}

	debugC(9, kDebugScripts, "Threads:%d X:%d D:%d F:%d T:%d O:%d", numThreads, numExecute,
		   numWaitDelay, numWaitFrames, numWaitSemi, numWaitOther);
}

void Thread::dispatch() {
	Thread *th, *nextThread;
	logThreadCounts();

	for (th = threadList.first(); th; th = nextThread) {
		nextThread = threadList.next(th);

		if (th->_flags & (kTFFinished | kTFAborted)) {
			delete th;
			continue;
		}

		th->wakeIfReady();

		do {
			if (th->_flags & (kTFWaiting | kTFFinished | kTFAborted))
				break;

			if (th->interpret())
				goto break_thread_loop;
		} while (th->_flags & kTFSynchronous);
	}
break_thread_loop:;
}

//-----------------------------------------------------------------------
//	Run scripts which are on the queue

void dispatchScripts() { Thread::dispatch(); }

//-----------------------------------------------------------------------
//	Run a script until finished

scriptResult Thread::run() {
	int i = 4000;

	while (i--) {
		//  If script stopped, then return
		if (_flags & (kTFWaiting | kTFFinished | kTFAborted)) {
			if (_flags & kTFFinished)
				return kScriptResultFinished;
			if (_flags & kTFWaiting)
				return kScriptResultAsync;
			return kScriptResultAborted;
			// can't ever fall thru here...
		}

		//  run the script some more...
		interpret();
	}
	error("Thread timed out!\n");
}

//-----------------------------------------------------------------------
//	Convert to extended thread

void Thread::setExtended() {
	if (!(_flags & kTFExtended)) {
		_flags |= kTFExtended;
		extendedThreadLevel++;
	}
}

//-----------------------------------------------------------------------
//	Convert back to regular thread

void Thread::clearExtended() {
	if (_flags & kTFExtended) {
		_flags &= ~kTFExtended;
		extendedThreadLevel--;
	}
}

} // namespace Saga2
