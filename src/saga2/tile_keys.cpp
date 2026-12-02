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
#include "saga2/detection.h"
#include "saga2/display.h"
#include "saga2/tilemode.h"
#include "saga2/tile.h"
#include "saga2/setup.h"
#include "saga2/objects.h"
#include "saga2/grabinfo.h"
#include "saga2/mouseimg.h"
#include "saga2/motion.h"
#include "saga2/task.h"
#include "saga2/transit.h"
#include "saga2/magic.h"
#include "saga2/sensor.h"
#include "saga2/timers.h"
#include "saga2/intrface.h"
#include "saga2/dispnode.h"
#include "saga2/uidialog.h"
#include "saga2/contain.h"
#include "saga2/saveload.h"
#include "saga2/oncall.h"

namespace Saga2 {
#define CHEATMOVE 1
bool uiKeysEnabled = true;
char lastUnusedKey = '\0';
extern int16 speechButtonCount;
extern ObjectID selectedObject;
extern bool nudge;
void abortSpeech();
void toggleMusic();
void cheatMove(int16 key);
void toggleAgression(PlayerActorID brother, bool all);
void toggleBanding(PlayerActorID brother, bool all);
void toggleIndivMode();
static bool mapShortcutAvailable(int16 qualifiers) {
	if (!uiKeysEnabled)
		return false;
	if (qualifiers & (kQualifierControl | kQualifierAlt))
		return false;
	if (g_vm->_mouseInfo->getObject())
		return false;
	return !leftButtonState() && !rightButtonState();
}

static void useCarriedMap(Actor *a, int16 qual) {
	if (!mapShortcutAvailable(qual))
		return;

	// Supported DOS profile: LIST/PRO\0 entry 320, inventory script 1149.
	const int mapPrototype = 320;
	RecursiveContainerIterator iter(a);
	GameObject *item = nullptr;
	bool found = false;
	for (ObjectID id = iter.first(&item); id != Nothing; id = iter.next(&item)) {
		if (item->proto() == g_vm->_objectProtos[mapPrototype]) {
			MotionTask::useObject(*a, *item);
			found = true;
			break;
		}
	}
	if (!found)
		StatusMsg("No map carried by the selected brother.");
}

static void closeMapOverlay() {
	if (uiKeysEnabled) {
		ContainerWindow *container = nullptr;
		for (auto it = g_vm->_toolBase->bottomWindowIterator();
			 it != g_vm->_toolBase->topWindowIterator(); ++it) {
			if (auto *window = dynamic_cast<ContainerWindow *>(*it))
				container = window;
		}
		if (container) {
			// Use the close button's object scripts and deferred cleanup.
			gEvent ev = {};
			ev.window = container;
			ev.eventType = kEventNewValue;
			ev.value = 1;
			cmdCloseButtonFunc(ev);
			return;
		}
		OptionsDialog();
	}
}

void waitOnMap(Actor *a);

static int mindShortcut(int key) {
	switch (key) {
	case 'i':
		return 0;
	case 's':
		return 1;
	default:
		return 2;
	}
}

static bool dispatchMapShortcut(int action, Actor *a, int16 qualifiers) {
	struct Shortcut {
		int key;
		void (*run)(Actor *, int16);
	};
	static const Shortcut shortcuts[] = {
		{' ',
		 +[](Actor *a, int16 qualifiers) {
			 abortSpeech();
			 if (uiKeysEnabled) {
				 waitOnMap(a);
			 }
		 }},
		{'a',
		 +[](Actor *a, int16 qualifiers) {
			 toggleAgression(getCenterActorPlayerID(), qualifiers & kQualifierShift);
		 }},
		{'b',
		 +[](Actor *a, int16 qualifiers) {
			 toggleBanding(getCenterActorPlayerID(), qualifiers & kQualifierShift);
		 }},
		{'\t', +[](Actor *a, int16 qualifiers) { toggleIndivMode(); }},
		{'1', +[](Actor *a, int16 qualifiers) { setCenterBrother(FTA_JULIAN + '1' - '1'); }},
		{'2', +[](Actor *a, int16 qualifiers) { setCenterBrother(FTA_JULIAN + '2' - '1'); }},
		{'3', +[](Actor *a, int16 qualifiers) { setCenterBrother(FTA_JULIAN + '3' - '1'); }},
		{'o', +[](Actor *a, int16 qualifiers) { OptionsDialog(); }},
		{'g', +[](Actor *a, int16 qualifiers) { useCarriedMap(a, qualifiers); }},
		{'i',
		 +[](Actor *a, int16 qualifiers) {
			 OpenMindContainer(getCenterActorPlayerID(), true, mindShortcut('i'));
		 }},
		{'s',
		 +[](Actor *a, int16 qualifiers) {
			 OpenMindContainer(getCenterActorPlayerID(), true, mindShortcut('s'));
		 }},
		{'k',
		 +[](Actor *a, int16 qualifiers) {
			 OpenMindContainer(getCenterActorPlayerID(), true, mindShortcut('k'));
		 }},
		{'m', +[](Actor *a, int16 qualifiers) { toggleMusic(); }},
		{0x1b,
		 +[](Actor *a, int16 qualifiers) { // Escape key
			 closeMapOverlay();
		 }},
	};
	for (const auto &shortcut : shortcuts) {
		if (shortcut.key == action) {
			shortcut.run(a, qualifiers);
			return true;
		}
	}
	return false;
}

void TileModeHandleKey(int16 key, int16 qual) {
	TilePoint Pos, ActorTP;
	Actor *a = getCenterActor();
	Location l(a->getLocation(), a->IDParent());

	// GameObject *object = (GameObject *)getCenterActor();

	lastUnusedKey = '\0';
	// This is for moving center actor in cardinal directions
	// by amount specified by loc const int moveDist and using keypad
	// without num lock on

#if CHEATMOVE
	cheatMove(key);
#endif
	//  If there is currently a speech balloon up, and the
	//  speech balloon has embedded buttons, then disallow
	//  user input -- except that for now we will still allow
	//  the special 'quit' key.
	if (speechButtonCount > 0) {
		if (key != 0x1b && key != 'b')
			return;
	}

	//-----------------------------------------------------------------------

	const int action = tolower(key);
	if (!uiKeysEnabled && action != ' ' && action != 'm')
		return;

	if (!dispatchMapShortcut(action, a, qual))
		lastUnusedKey = key;
}

//-----------------------------------------------------------------------
//	Handle mouse actions on the tile map "control".

#if CHEATMOVE
void cheatMove(int16 key) {
	if (selectedObject == Nothing)
		return;

	if (tolower(key) == 'n') {
		nudge = !nudge;
		return;
	}

	union {
		int16 key1;
		char key_ch[2];
	} get;

	GameObject *obj = GameObject::objectAddress(selectedObject);
	TilePoint t = obj->getLocation();
	int moveDist = nudge ? 1 : 64;

	get.key1 = key;

	if (get.key_ch[0] == 0) {
		switch (get.key_ch[1]) {
		case 72: // Up
			t.u += moveDist;
			t.v += moveDist;
			obj->move(t);
			break;

		case 80: // Down
			t.u -= moveDist;
			t.v -= moveDist;
			obj->move(t);
			break;

		case 73: // Up Right
			t.u += moveDist;
			obj->move(t);
			break;

		case 71: // Up Left
			t.v += moveDist;
			obj->move(t);
			break;

		case 81: // Down Right
			t.v -= moveDist;
			obj->move(t);
			break;

		case 79: // Down Left
			t.u -= moveDist;
			obj->move(t);
			break;

		case 75: // Left
			t.u -= moveDist;
			t.v += moveDist;
			obj->move(t);
			break;

		case 77: // Right
			t.u += moveDist;
			t.v -= moveDist;
			obj->move(t);
			break;
		}
		WriteStatusF(3, "U %d V %d Z %d", t.u, t.v, t.z);
	}
}
#endif
} // namespace Saga2
