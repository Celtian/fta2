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
#include "saga2/cmisc.h"
#include "saga2/fta.h"
#include "saga2/panel.h"
#include "saga2/gtextbox.h"

namespace Saga2 {
extern gFont *mainFont;
extern StaticRect editBaseRect;
/****** gtextbox.cpp/gTextBox::insertText ****************************
 *
 *   NAME
 *       gTextBox::insertText -- insert text at current cursor position
 *
 *   SYNOPSIS
 *       success = textBox->insertText( newText, length );
 *
 *       bool gTextBox::insertText( char *, int );
 *
 *   FUNCTION
 *       This function inserts the text string "newText" into the
 *       text box at the current cursor position. If a range of
 *       characters are selected, they will be deleted and replaced
 *       with the new text. The text box will be redrawn in any case.
 *
 *   INPUTS
 *       newText     The text string to insert.
 *
 *       length      How many characters to insert.
 *
 *   RESULT
 *       true if there was enough room in the buffer to insert the text.
 *
 **********************************************************************
 */
bool gTextBox::insertText(char *newText, int length) {
	int16 selStart = MIN(_cursorPos, _anchorPos), selWidth = ABS(_cursorPos - _anchorPos),
		  selEnd = selStart + selWidth;

	if (length == -1)
		length = strlen(newText);

	//  If inserting the text would make the string too long,
	//  then don't insert it.

	if (_currentLen[_index] - selWidth + length >= _maxLen)
		return false;

	//  Move the text after the selection to where it will be
	//  after the insertion.

	if (selEnd < _currentLen[_index]) {
		memmove(_fieldStrings[_index] + selStart + length, _fieldStrings[_index] + selEnd,
				_currentLen[_index] - selEnd);
	}

	//  Move the inserted text, if any, to the opening

	if (length > 0) {
		memmove(_fieldStrings[_index] + selStart, newText, length);
	}

	//  Set the insertion point to the end of the new text.

	_cursorPos = _anchorPos = selStart + length;
	_currentLen[_index] += (length - selWidth);
	_fieldStrings[_index][_currentLen[_index]] = '\0';

	return true;
}

/****** gtextbox.cpp/gTextBox::setText *******************************
 *
 *   NAME
 *       gTextBox::setText -- set the text in the text box.
 *
 *   SYNOPSIS
 *       textBox->setText( newText );
 *
 *       void gTextBox::setText( char * );
 *
 *   FUNCTION
 *       This function replaces the contents of the text buffer with
 *       the string "newText" which is assumed to be NULL-terminated.
 *       The text box is redrawn.
 *
 *   INPUTS
 *       newText     A null terminated string.
 *
 *   RESULT
 *       none
 *
 **********************************************************************
 */
void gTextBox::setText(char *newText) {
	int16 len = MIN((int)(strlen(newText)), (int)(_maxLen - 1));

	_cursorPos = 0;
	_anchorPos = _currentLen[_index];

	insertText(newText, len);
	_cursorPos = _anchorPos = 0;

	if (_window.isOpen())
		drawContents();
}

//-----------------------------------------------------------------------

void gTextBox::setEditExtent(const Rect16 &r) {
	_editRect.x = r.x;
	_editRect.y = r.y;
	_editRect.width = r.width;
	_editRect.height = r.height;
}

//-----------------------------------------------------------------------

bool gTextBox::activate(gEventType why) {
	if (why == kEventAltValue) { // momentarily depress
		_selected = 1;
		notify(why, 0); // notify App of successful hit
		return true;
	}
	_isActiveCtl = true;
	if (!_selected) {
		enSelect(_index);
	}
	_selected = 1;
	_fullRedraw = true;
	draw();
	if (why == kEventNone)
		return true;
	return gPanel::activate(why);
}

//-----------------------------------------------------------------------

void gTextBox::deactivate() {
	_selected = 0;
	_isActiveCtl = false;
	draw();
	_fullRedraw = true;
	gPanel::deactivate();
}

//-----------------------------------------------------------------------

void gTextBox::prepareEdit(int which) {
	if (!_displayOnly) {
		if (_undoBuffer)
			memcpy(_undoBuffer, _fieldStrings[which], _currentLen[which] + 1);
		_undoLen = _currentLen[which];
	}
}

//-----------------------------------------------------------------------

bool gTextBox::changed() {
	if (_undoBuffer && _editing) {
		return memcmp(_undoBuffer, _fieldStrings[_index], _currentLen[_index] + 1);
	}
	return false;
}

//-----------------------------------------------------------------------

void gTextBox::commitEdit() {
	if (_undoBuffer && changed()) {
		memcpy(_undoBuffer, _fieldStrings[_index], _currentLen[_index] + 1);
		_undoLen = _currentLen[_index];
		_cursorPos = _anchorPos = _currentLen[_index];
		notify(kEventNewValue, 1); // tell app about new value
	}
}

//-----------------------------------------------------------------------

void gTextBox::revertEdit() {
	if (_undoBuffer && changed()) {
		_cursorPos = _anchorPos = _currentLen[_index] = _undoLen;
		memcpy(_fieldStrings[_index], _undoBuffer, _currentLen[_index] + 1);
		notify(kEventNewValue, 0); // tell app about new value
	}
}

//-----------------------------------------------------------------------
// LINE SELECTION

//-----------------------------------------------------------------------
// Choose the part of the list to display & the specific Item in that list

bool gTextBox::editKey(gPanelMessage &msg, int16 selStart, int16 selWidth) {
	uint16 key = msg._key;
	switch (key) {
	case Native::KEYCODE_LEFT:
		if (_anchorPos > 0)
			_anchorPos--;
		if (!(msg._qualifier & kQualifierShift))
			_cursorPos = _anchorPos;
		break;

	case Native::KEYCODE_RIGHT:
		if (_anchorPos < _currentLen[_index])
			_anchorPos++;
		if (!(msg._qualifier & kQualifierShift))
			_cursorPos = _anchorPos;
		break;

	case Native::KEYCODE_HOME:
		_cursorPos = 0;
		_anchorPos = 0;
		break;

	case Native::KEYCODE_END:
		_cursorPos = _currentLen[_index];
		_anchorPos = _currentLen[_index];
		break;

	case Native::KEYCODE_z: // Alt-Z
		if (msg._qualifier & (kQualifierControl | kQualifierAlt)) {
			if (_undoBuffer) {
				_cursorPos = _anchorPos = _currentLen[_index] = _undoLen;
				memcpy(_fieldStrings[_index], _undoBuffer, _currentLen[_index] + 1);
				notify(kEventAltValue, 0); // tell app about new value
			}
		} else {
			//  Insert text, if it will fit

			if (insertText((char *)&key, 1) == false)
				return false;
			notify(kEventAltValue, 0); // tell app about new value
		}
		break;

	case Native::ASCII_BACKSPACE:
		if (selWidth == 0) { // if insertion point
			if (selStart < 1)
				return false; // if at start, do nothing
			selStart--;		  // if I-bar, backup 1 char
			selWidth = 1;	  // delete 1 char
		}

		//  Delete N chars
		memmove(_fieldStrings[_index] + selStart, _fieldStrings[_index] + selStart + selWidth,
				_currentLen[_index] - (selStart + selWidth));
		_cursorPos = _anchorPos = selStart; // adjust cursor pos
		_currentLen[_index] -= selWidth;	// adjust str len
		notify(kEventAltValue, 0);			// tell app about new value
		break;

	case Native::KEYCODE_DELETE:
		if (selWidth == 0) { // if insertion point
			// don't delete if at end
			if (selStart >= _currentLen[_index])
				return false;
			selWidth = 1; // delete 1 char
		}

		//  Delete N chars
		memmove(_fieldStrings[_index] + selStart, _fieldStrings[_index] + selStart + selWidth,
				_currentLen[_index] - (selStart + selWidth));
		_cursorPos = _anchorPos = selStart; // adjust cursor pos
		_currentLen[_index] -= selWidth;	// adjust str len
		notify(kEventAltValue, 0);			// tell app about new value
		break;

	case Native::ASCII_TAB:
		return false;

	default:
		if (_flags & kTextBoxNoFilter)
			return false;

		if (key >= Native::KEYCODE_SPACE &&		// 32 (First printable character)
			key <= Native::KEYCODE_KP_EQUALS && // 272 (Last printable character)
			key != Native::KEYCODE_DELETE) {
			//  Insert text, if it will fit

			if (insertText((char *)&key, 1) == false)
				return false;
			notify(kEventAltValue, 0); // tell app about new value
		}

		break;
	}
	return true;
}

bool gTextBox::keyStroke(gPanelMessage &msg) {
	gPort &port = _window._windowPort;
	int16 selStart = MIN(_cursorPos, _anchorPos), selWidth = ABS(_cursorPos - _anchorPos);
	uint16 key = msg._key;

	//  Process the various keystrokes...
	if (_editing && _cursorPos > _anchorPos) {
		_cursorPos = _anchorPos;
		_anchorPos = _cursorPos;
	}

	switch (key) {
	case Native::KEYCODE_UP:
		selectionUp(1);
		return true;

	case Native::KEYCODE_DOWN:
		selectionDown(1);
		return true;

	case Native::KEYCODE_PAGEUP:
		selectionUp(_linesPerPage);
		return true;

	case Native::KEYCODE_PAGEDOWN:
		selectionDown(_linesPerPage);
		return true;
	}

	if (key == Native::ASCII_RETURN) { // return key
		if (_editing) {
			commitEdit();
			if (!(_flags & kTextBoxStayActive))
				deactivate(); // deactivate the text box
		}

		if (_onEnter != nullptr) {
			gEvent ev;
			ev.eventType = kEventKeyDown;
			ev.value = 1;
			ev.panel = _parent;
			(*_onEnter)(ev);
		}

		return true;
	} else if (key == Native::ASCII_ESCAPE) { // escape key
		revertEdit();
		deactivate(); // deactivate the text box
		if (_onEscape != nullptr) {
			gEvent ev;
			ev.eventType = kEventKeyDown;
			ev.value = 1;
			ev.value = 1;
			ev.panel = this; //_parent;
			(*_onEscape)(ev);
		}

		if (_flags & kTextBoxNoFilter)
			return false;
		return true;
	} else if (_editing) {
		if (!editKey(msg, selStart, selWidth))
			return false;
	}

	if (_editing) {
		_fieldStrings[_index][_currentLen[_index]] = '\0';

		//  Now, redraw the contents.

		SAVE_GPORT_STATE(port);				 // save pen color, etc.
		g_vm->_pointer->hide(port, _extent); // hide mouse pointer

		drawContents(); // draw the string

		g_vm->_pointer->show(port, _extent); // show mouse pointer

		return true;
	}
	return false;
}

//-----------------------------------------------------------------------
// PUBLIC INTERFACE

//-----------------------------------------------------------------------

} // namespace Saga2
