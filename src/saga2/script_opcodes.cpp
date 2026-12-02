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
#include "saga2/script_internal.h"
#include "saga2/code.h"
#include "saga2/tile.h"
#include "saga2/mission.h"
#include "saga2/hresmgr.h"
#include "saga2/saveload.h"
#include "saga2/actor.h"

namespace Saga2 {
#define IMMED_WORD(w)                                                                              \
	((w = *pc++), (w |= (*pc++) << 8));                                                            \
	debugC(3, kDebugScripts, "IMMED_WORD(%d 0x%04x)", w, w)
#define BRANCH(w)                                                                                  \
	pc = _codeSeg + (w);                                                                           \
	debugC(3, kDebugScripts, "BRANCH(%ld 0x%04lx)", long(pc - _codeSeg), long(pc - _codeSeg))

#define D_OP(x)                                                                                    \
	debugC(1, kDebugScripts, "[%04ld 0x%04lx]: %s", long(pc - _codeSeg - 1),                       \
		   long(pc - _codeSeg - 1), #x)
#define D_OP1(x)                                                                                   \
	debugC(1, kDebugScripts, "[%04ld 0x%04lx]: %s = %d", long(pc - _codeSeg - 1),                  \
		   long(pc - _codeSeg - 1), #x, *stack)
#define D_OP2(x)                                                                                   \
	debugC(1, kDebugScripts, "[%04ld 0x%04lx]: %s [%p] = %d", long(pc - _codeSeg - 1),             \
		   long(pc - _codeSeg - 1), #x, (void *)addr, *stack)
#define D_OP3(x)                                                                                   \
	debugC(1, kDebugScripts, "[%04ld 0x%04lx]: %s [%p] %d", long(pc - _codeSeg - 1),               \
		   long(pc - _codeSeg - 1), #x, (void *)addr, *addr)

void Thread::switchBranch(uint8 *&pc, int16 *&stack) {
	int16 n, w;
	D_OP(kOpJmpSwitch);
	IMMED_WORD(n); // n = number of cases
	w = *stack++;  // w = value on stack
	{
		uint16 val, jmp;

		while (n--) {
			IMMED_WORD(val); // val = case value
			IMMED_WORD(jmp); // jmp = address to jump to
			debugC(3, kDebugScripts, "Case %d: jmp %d", val, jmp);

			if (w == val) {	 // if case values match
				BRANCH(jmp); // jump to case
				break;
			}
		}
		if (n < 0) {
			IMMED_WORD(jmp); // def = jump offset for default
			BRANCH(jmp);	 // take default jump
		}
	}
}

void Thread::randomBranch(uint8 op, uint8 *&pc, int16 *&stack) {
	int16 n;

	if (op == kOpJmp_seedrandom)
		D_OP(kOpJmp_seedrandom);
	else
		D_OP(op_random);

	if (op == kOpJmpRandom) {
		IMMED_WORD(n);									  // n = number of cases
		IMMED_WORD(n);									  // total probability
		n = (uint16)(g_vm->_rnd->getRandomNumber(n - 1)); // random number between 0 and n-1
	} else {
		int16 seed, r;

		seed = *stack++; // the seed value
		IMMED_WORD(r);	 // n = restriction
		IMMED_WORD(n);	 // n = number of cases
		IMMED_WORD(n);	 // total probability

		n = RRandom(n, r, seed);
	}

	for (;;) {
		uint16 val, jmp;

		IMMED_WORD(val); // val = probability of this case
		IMMED_WORD(jmp); // jmp = address to jump to

		n -= val;		 // subtract prob from overall prob
		if (n < 0) {	 // if number within range
			BRANCH(jmp); // jump to prob
			break;
		}
	}
}

bool Thread::executeBinary(uint8 op, const uint8 *pc, int16 *&stack) {
	struct BinaryOperation {
		int16 (*apply)(int16, int16) = nullptr;
		const char *name = nullptr;
	};
	static const auto operations = [] {
		std::array<BinaryOperation, kOpLxor - kOpAdd + 1> result{};
		result[kOpAdd - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left + right); },
								   "kOpAdd"};
		result[kOpSub - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left - right); },
								   "kOpSub"};
		result[kOpMul - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left * right); },
								   "kOpMul"};
		result[kOpDiv - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left / right); },
								   "kOpDiv"};
		result[kOpMod - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left % right); },
								   "kOpMod"};
		result[kOpEq - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left == right); },
								  "kOpEq"};
		result[kOpNe - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left != right); },
								  "kOpNe"};
		result[kOpGt - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left > right); },
								  "kOpGt"};
		result[kOpLt - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left < right); },
								  "kOpLt"};
		result[kOpGe - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left >= right); },
								  "kOpGe"};
		result[kOpLe - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left <= right); },
								  "kOpLe"};
		result[kOpRsh - kOpAdd] = {
			+[](int16 left, int16 right) -> int16 { return (left >> right); }, "kOpRsh"};
		result[kOpLsh - kOpAdd] = {
			+[](int16 left, int16 right) -> int16 { return (left << right); }, "kOpLsh"};
		result[kOpAnd - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left & right); },
								   "kOpAnd"};
		result[kOpOr - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left | right); },
								  "kOpOr"};
		result[kOpXor - kOpAdd] = {+[](int16 left, int16 right) -> int16 { return (left ^ right); },
								   "kOpXor"};
		result[kOpLand - kOpAdd] = {
			+[](int16 left, int16 right) -> int16 { return (left && right); }, "kOpLand"};
		result[kOpLor - kOpAdd] = {
			+[](int16 left, int16 right) -> int16 { return (left || right); }, "kOpLor"};
		result[kOpLxor - kOpAdd] = {
			+[](int16 left, int16 right) -> int16 { return (left && !right) || (!left && right); },
			"kOpLxor"};
		return result;
	}();
	if (op < kOpAdd || op > kOpLxor || !operations[op - kOpAdd].apply)
		return false;
	const auto &operation = operations[op - kOpAdd];
	debugC(1, kDebugScripts, "[%04ld 0x%04lx]: %s", long(pc - _codeSeg - 1),
		   long(pc - _codeSeg - 1), operation.name);
	const int16 result = operation.apply(stack[1], stack[0]);
	*++stack = result;
	return true;
}

bool Thread::executeStack(uint8 op, uint8 *&pc, int16 *&stack) {
	uint8 *addr;
	int16 w;
	switch (op) {
	case kOpDup:
		--stack;
		*stack = stack[1]; // duplicate value on stack
		D_OP1(kOpDup);
		break;

	case kOpDrop: // drop word on stack
		D_OP(kOpDrop);
		stack++;
		break;

	case kOpZero: // constant integer of zero
		D_OP(kOpZero);
		*--stack = 0; // push integer on stack
		break;

	case kOpOne: // constant integer of one
		D_OP(kOpOne);
		*--stack = 1; // push integer on stack
		break;

	case kOpStrlit:	   // string literal (also pushes word)
	case kOpConstint:  // constant integer
		IMMED_WORD(w); // pick up word after opcode
		*--stack = w;  // push integer on stack

		if (op == kOpStrlit)
			D_OP1(kOpStrlit);
		else
			D_OP1(kOpConstint);
		break;

	case kOpGetflag:					  // get a flag
		addr = bitAddress(this, &pc, &w); // get address of bit
		*--stack = ((*addr) & w) ? 1 : 0; // true or false if bit set
		D_OP2(kOpGetflag);
		break;

	case kOpGetint:					   // read from integer field (mode)
		addr = byteAddress(this, &pc); // get address of integer
		*--stack = *(uint16 *)addr;	   // get integer from address
		D_OP2(kOpGetint);
		break;

	case kOpGetbyte:				   // read from integer field (mode)
		addr = byteAddress(this, &pc); // get address of integer
		*--stack = *addr;			   // get byte from address
		D_OP2(kOpGetbyte);
		break;

		//  Note that in the current implementation, "put" ops leave
		//  the value that was stored on the stack. We mat also do a
		//  'vput' which consumes the variable.

	case kOpPutflag:					  // put to flag bit (mode)
		addr = bitAddress(this, &pc, &w); // get address of bit
		if (*stack)
			*addr |= w; // set bit if stack non-zero
		else
			*addr &= ~w; // else clear it
		D_OP3(kOpPutflag);
		break;

	case kOpPutflagV:					  // put to flag bit (mode)
		addr = bitAddress(this, &pc, &w); // get address of bit
		if (*stack++)
			*addr |= w; // set bit if stack non-zero
		else
			*addr &= ~w; // else clear it
		D_OP3(kOpPutflagV);
		break;

	case kOpPutint:					   // put to integer field (mode)
		addr = byteAddress(this, &pc); // get address of integer
		*(uint16 *)addr = *stack;	   // put integer to address
		D_OP3(kOpPutint);
		break;

	case kOpPutintV:				   // put to integer field (mode)
		addr = byteAddress(this, &pc); // get address of integer
		*(uint16 *)addr = *stack++;	   // put integer to address
		D_OP3(kOpPutintV);
		break;

	case kOpPutbyte:				   // put to byte field (mode)
		addr = byteAddress(this, &pc); // get address of integer
		*addr = *stack;				   // put integer to address
		D_OP3(kOpPutbyte);
		break;

	case kOpPutbyteV:				   // put to byte field (mode)
		addr = byteAddress(this, &pc); // get address of integer
		*addr = *stack++;			   // put integer to address
		D_OP3(kOpPutbyteV);
		break;

	default:
		return false;
	}
	return true;
}

bool Thread::executeMember(uint8 op, uint8 *&pc, int16 *&stack) {
	uint8 *addr;
	int16 n, w;
	C_Call *cfunc;
	if (op == kOpCallMember)
		D_OP(kOpCallMember);
	else
		D_OP(kOpCallMemberV);

	n = *pc++; // get argument count
	w = *pc++; // index of member function

	{
		uint16 *vtable, *vtableEntry, seg, offset;

		//  REM: We need a more deterministic way to
		//  set up the c function tables.

		CallTable *callTab = &globalCFuncs;

		//  Get the address of the object
		addr = objectAddress(this, &pc, seg, offset);

		//  Handle the case of a builtin object which computes the
		//  vtable address in a different way.

		if ((int16)seg < 0) {
			vtable = builtinVTableAddress((int16)seg, addr, &callTab);
		} else {
			vtable = (uint16 *)segmentAddress(((int16 *)addr)[0], ((int16 *)addr)[1]);
		}

		vtableEntry = vtable + (w * 2);

		if (vtable == nullptr) {
			//  Do nothing...
		} else if (vtableEntry[0] != 0xffff) { // It's a SAGA func
			_programCounter.offset = (pc - _codeSeg);

			//  Push the address of the object
			*--stack = offset;
			*--stack = seg;
			//  Push number of args. including 'this'
			*--stack = n + 2;

			// push the program counter
			*--stack = _programCounter.offset;
			*--stack = _programCounter.segment;

			//  Get the segment of the member function, and
			//  determine it's real address (save segment number
			//  into thread).
			w = vtableEntry[0];
			_programCounter.segment = w;
			// RUnlockHandle((RHANDLE)_codeSeg);
			_codeSeg = scriptRes->loadIndexResource(w, "saga code segment");

			// store pc-offset into pc
			_programCounter.offset = vtableEntry[1];

			// calculate PC address
			pc = (_codeSeg) + _programCounter.offset;
			print_script_name(pc, objectName(seg, offset));

			return false;
		} else if (vtableEntry[1] != 0xffff) { // It's a C func
			//  Save the ID of the invoked object
			ObjectID saveID = _threadArgs.invokedObject;

			//  Get the function number
			w = vtableEntry[1];
			if (w < 0 || w >= callTab->numEntries)
				error("Invalid member function number");

			//  Set up thread-specific vars
			_thisObject = addr;
			_argCount = n;
			_threadArgs.invokedObject = offset;

			//  Get address of function and call it.
			cfunc = callTab->table[w];
			_returnVal = cfunc(stack); // call the function

			//  Restore object ID from thread args
			_threadArgs.invokedObject = saveID;

			//  Pop args off of the stack
			stack += n;

			//  Push the return value onto the stack if it's
			//  not a 'void' call.
			if (op == kOpCallMember) {
				*--stack = _returnVal;	   // onto the stack
				_flags |= kTFExpectResult; // script expecting result
			} else
				_flags &= ~kTFExpectResult; // script not expecting result

			//  if the thread is asleep, then break interpret loop

			return (_flags & kTFAsleep) != 0;
		}
		// else it's a NULL function (i.e. pure virtual)
	}

	//  REM: Call the member function

	if (op == kOpCallMember) // push the return value
		*--stack = 0;		 // onto the stack

	return false;
}

bool Thread::executeBranch(uint8 op, uint8 *&pc, int16 *&stack) {
	int16 w;
	switch (op) {
	case kOpJmpTrueV:
		D_OP(kOpJmpTrueV);
		IMMED_WORD(w); // pick up word after address
		if (*stack++ != 0) {
			BRANCH(w); // if stack is non-zero, jump
		}
		break;

	case kOpJmpFalseV:
		D_OP(kOpJmpFalseV);
		IMMED_WORD(w); // pick up word after address
		if (*stack++ == 0) {
			BRANCH(w); // if stack is zero, jump
		}
		break;

	case kOpJmpTrue:
		D_OP(op_true);
		IMMED_WORD(w); // pick up word after address
		if (*stack != 0) {
			BRANCH(w); // if stack is non-zero. jump
		}
		break;

	case kOpJmpDalse:
		D_OP(op_false);
		IMMED_WORD(w); // pick up word after address
		if (*stack == 0) {
			BRANCH(w); // if stack is zero, jump
		}
		break;

	case kOpJmp:
		D_OP(kOpJmp);
		IMMED_WORD(w); // pick up word after address
		BRANCH(w);	   // jump relative to module
		break;

	case kOpJmpSwitch:
		switchBranch(pc, stack);
		break;
	case kOpJmp_seedrandom:
	case kOpJmpRandom:
		randomBranch(op, pc, stack);
		break;

	default:
		return false;
	}
	return true;
}

bool Thread::executeNativeCall(uint8 op, uint8 *&pc, int16 *&stack) {
	int16 w, n;
	C_Call *cfunc;
	if (op == kOpCcall)
		D_OP(kOpCcall);
	else
		D_OP(op_call_v);

	n = *pc++;	   // get argument count
	IMMED_WORD(w); // get function number
	if (w < 0 || w >= globalCFuncs.numEntries)
		error("Invalid function number");

	cfunc = globalCFuncs.table[w];
	_argCount = n;
	_returnVal = cfunc(stack); // call the function

	stack += n; // pop args of of the stack

	if (op == kOpCcall) {		   // push the return value
		*--stack = _returnVal;	   // onto the stack
		_flags |= kTFExpectResult; // script expecting result
	} else
		_flags &= ~kTFExpectResult; // script not expecting result

	return (_flags & kTFAsleep) != 0;
}

bool Thread::returnFromCall(uint8 op, uint8 *&pc, int16 *&stack) {
	int16 n;
	stack = (int16 *)(_stackBase + _framePtr); // pop autos
	_framePtr = *stack++;					   // restore frame pointer

	if (stack >= (int16 *)(_stackBase + _stackSize - initialStackFrameSize)) {
		//  Halt the thread here, wait for death
		_programCounter.offset = (pc - (_codeSeg));
		_stackPtr = (uint8 *)stack;
		_flags |= kTFFinished;
		return true;
	} else {
		_programCounter.segment = *stack++;
		_programCounter.offset = *stack++;

		// RUnlockHandle((RHANDLE)_codeSeg);
		_codeSeg = scriptRes->loadIndexResource(_programCounter.segment, "saga code segment");
		pc = (_codeSeg) + _programCounter.offset;

		n = *stack++; // get argument count from call
		stack += n;	  // pop that many args

		if (op == kOpReturn)	   // if not void
			*--stack = _returnVal; // push return value
	}
	return false;
}

bool Thread::executeUnary(uint8 op, uint8 *&pc, int16 *&stack) {
	uint8 *addr;
	switch (op) {
	case kOpNegate:
		D_OP(kOpNegate);
		*stack = -*stack;
		break; // negate TOS
	case kOpNot:
		D_OP(kOpNot);
		*stack = !*stack;
		break; // not TOS
	case kOpCompl:
		D_OP(kOpCompl);
		*stack = ~*stack;
		break; // complement TOS

	case kOpIncV:
		D_OP(kOpIncV);
		addr = byteAddress(this, &pc); // get address of integer
		*(uint16 *)addr += 1;		   // bump value by one
		break;

	case kOpDecV:
		D_OP(kOpDecV);
		addr = byteAddress(this, &pc); // get address of integer
		*(uint16 *)addr -= 1;		   // bump value by one
		break;

	case kOpPostinc:
		D_OP(kOpPostinc);
		addr = byteAddress(this, &pc); // get address of integer
		*--stack = *(uint16 *)addr;	   // get integer from address
		*(uint16 *)addr += 1;		   // bump value by one
		break;

	case kOpPostdec:
		D_OP(kOpPostdec);
		addr = byteAddress(this, &pc); // get address of integer
		*--stack = *(uint16 *)addr;	   // get integer from address
		*(uint16 *)addr -= 1;		   // bump value by one
		break;

	default:
		return false;
	}
	return true;
}

} // namespace Saga2
