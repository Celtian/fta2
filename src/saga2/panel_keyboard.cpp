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
#include "saga2/panel.h"
#include "saga2/detection.h"
#include "saga2/fontlib.h"
#include "saga2/floating.h"
#include "saga2/display.h"
#include "saga2/gbevel.h"
#include "saga2/document.h"
#include "saga2/contain.h"

namespace Saga2 {
extern int lockUINest;
bool gToolBase::activateAccelerator(gWindow *w, uint16 k) {
	if (k == 0)
		return false;
	// Special key codes are outside the unsigned-char range accepted by toupper.
	if (k <= 255)
		k = toupper(k);
	gPanel *ctl = w->keyTest(k);
	if (!ctl)
		return false;
	if (_activePanel == ctl)
		return true;
	if (_activePanel)
		_activePanel->deactivate();
	if (!ctl->activate(kEventKeyDown))
		return false;
	_activePanel = ctl;
	return true;
}

void gToolBase::handleKeyStroke(Native::Event &event) {
	gWindow *w = _activeWindow;

	uint16 key = event.kbd.ascii; // FIXME
	uint16 qualifier = 0;

	if (event.kbd.flags & Native::KBD_SHIFT)
		qualifier |= kQualifierShift;

	if (event.kbd.flags & Native::KBD_CTRL)
		qualifier |= kQualifierControl;

	if (event.kbd.flags & Native::KBD_ALT)
		qualifier |= kQualifierAlt;

	_msg._pickAbsPos = _pickPos;
	_msg._pointerEnter = 0;
	_msg._pointerLeave = 0;
	_msg._key = key;
	_msg._qualifier = qualifier;
	_msg._timeStamp = g_platform->getMillis();

	if (_activePanel) {				// send keystroke to active panel
		setMsg(_msg, _activePanel); // set up gPanelMessage
		if (_activePanel->keyStroke(_msg))
			return;
	}

	//  Now, search the contents of the window for a control with
	//  the correct accelerator key

	if (!w)
		return;

	uint16 k = key;
	// uint8 k = key & 0xff;

	if (activateAccelerator(w, k))
		return;

	//  Try sending the message to the window

	if (w->keyStroke(_msg))
		return;

	// else send the message to the app.

	w->notify(kEventKeyDown, (qualifier << 16) | key);
}

void gToolBase::handleTimerTick(int32 tick) {
	_msg._pickAbsPos = _pickPos;
	_msg._pointerEnter = 0;
	_msg._pointerLeave = 0;
	_msg._timeStamp = tick;

	if (_activePanel) {				// send keystroke to active panel
		setMsg(_msg, _activePanel); // set up gPanelMessage
		_activePanel->timerTick(_msg);
	} else if (_mousePanel) {
		if (_mousePanel->_wantMousePoll) {
			setMsg(_msg, _mousePanel); // set up gPanelMessage
			_mousePanel->pointerMove(_msg);
		} else if (!_mouseHintSet && ((uint32)(tick - _lastMouseMoveTime) > 500)) {
			_mousePanel->onMouseHintDelay();
		}
	}
}

} // namespace Saga2
