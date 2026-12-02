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

// definitions
StaticRect editBaseRect = {7, 45, 314, 111};

/* ===================================================================== *
   Imports
 * ===================================================================== */

//  These are all things that need to be moved to their proper places.

extern gFont        *mainFont;

//-----------------------------------------------------------------------
// init

/****** gtextbox.cpp/gTextBox [class] ******************************
*
*   NAME
*       gTextBox class -- an editable text string control
*
*   FUNCTION
*       This class manifests as a "string gadget" or editable text
*       box. You supply the buffer of characters to be edited (although
*       it will create an undo buffer).
*
*       gTextBox has the ability to "pass through" some keystrokes
*       to the application (such as ESC and TAB) if desired.
*
*       It does not currently support the concept of cut & paste.
*
*       This class returns true to the "tabSelect" query indicating
*       that it is tab-selectable.
*
*   /h2/NOTIFICATIONS
*       This class sends a kEventNewValue whenever the text box becomes
*       deactivated. If the deactivation occurred because of the user
*       hitting return, then the value of the event will be 1; In all
*       other cases it is zero.
*
*       In addition, a kEventAltValue is sent for each character
*       typed. (Value is always 0). This is to allow other displays
*       to be dynamically updated as the user types.
*
*   SEE ALSO
*       gControl class
*       gTextBox::gTextBox
*       gTextBox::setValue
*
**********************************************************************
*/

/****** gtextbox.cpp/gTextBox::gTextBox ******************************
*
*   NAME
*       gTextBox::gTextBox -- constructor for editable text box
*
*   SYNOPSIS
*       new gTextBox( list, rect, title, buffer, length, flags, id, cmd );
*
*       gTextBox::gTextBox ( gPanelList &, const Rect16 &, char *,
*       /c/ char *, uint16, uint16, uint16, AppFunc * = NULL );
*
*   FUNCTION
*       The constructor for gTextBox initializes the cursor position,
*       scroll position, and text buffers. It also allocates a temporary
*       undo buffer which is deleted by the destructor.
*
*   INPUTS
*       list        Can be either a gWindow or a gPanelList. The newly
*                   constructed control will be placed on the contentsList
*                   of the gWindow or gPanelList. In addition, the panel's
*                   window pointer will be initialized to the gWindow
*                   argument, or to the gPanelList's gWindow pointer if
*                   a gPanelList is passed.
*
*       rect        Defines the rectangular area of the gControl.
*
*       title       The title of the text box.
*
*       buffer      The buffer to place the text in. If the buffer
*                   contains text initially, that text will be
*                   shown when the control is drawn.
*
*       length      The maximum length of the text buffer.
*
*       flag        Various flags which control operation of the
*                   text box:
*
*       /i/         kTextBoxAlignRight causes the text to
*                   be right-justified within the box.
*
*       /i/         kTextBoxAlignCenter causes the text to be centered within the box.
*
*       /i/         kTextBoxNoFilter indicates that non-edit keys
*                   (such as ESC and TAB) should be passed on to the
*                   application's AppFunc.
*
*       /i/         kTextBoxStayActive tells the text box not to
*                   deactivate when the user hits return.
*
*       id          A 16-bit Application-specific ID for this panel.
*
*       cmd         [Optional Argument] A pointer to the AppFunction
*                   for this panel. AppFunctions are application-defined
*                   callback functions, and should be created using the
*                   APPFUNC() macro.
*
*   RESULT
*
**********************************************************************
*/

gTextBox::gTextBox(
    gPanelList      &list,
    const Rect16    &box,
    gFont           *font,
    int8            height,
    int8            FGColor,
    int8            BGColor,
    int8            HLColor,
    byte            BGHLColor,
    byte            CRColor,
    const char      *title_,
    const char      *buffer,
    char            **stringBufs,
    uint16          length,
    uint16          flg,
    uint16          ident,
    bool            noEditing,
    AppFunc         *cmd,
    AppFunc         *cmdEnter,
    AppFunc         *cmdEscape)
	: gControl(list, box, title_, ident, cmd) {
	int16   i;


	_hilit                   = false;
	_noUndo                  = false;

	_index                   = 0;    // index into string array ( which string )
	_maxLen                  = length;
	_flags                   = flg;
	_currentLen[_index]     = buffer ? strlen(buffer) : 0;
	_cursorPos               = _anchorPos = _scrollPixels = 0;
	_undoBuffer              = new char[_maxLen + 1]();
	_textFont                = font;
	_oldFont                 = nullptr;
	_fontHeight              = height;
	_fontOffset              = _fontHeight + 2;

	_fontColorFore           = FGColor;
	_fontColorBack           = BGColor;
	_fontColorHilite         = HLColor;
	_fontColorBackHilite     = BGHLColor;
	_cursorColor             = CRColor;
	_linesPerPage            = (box.height / _fontOffset);
	_endLine                 = clamp(0, (_index + _linesPerPage), kNumEditLines);
	_oldMark                 = -1;

	_displayOnly             = noEditing;
	_editing                 = false;
	_editRect                = box;
	_editRect.height         = _fontHeight;
	_inDrag                  = false;
	_onEnter                 = cmdEnter;
	_onEscape                = cmdEscape;
	_isActiveCtl             = false;
	_selected                = 0;
	_parent                  = &list;

	_blinkStart = 0;
	_blinkX = 0;
	_blinkState = 0;

	// set the filedStrings pointer
	_fieldStrings = stringBufs;

	// get the size of each string
	for (i = 0; i < kNumEditLines; i++) {
		_exists[i] = ((stringBufs[i][0] & 0x80) == 0);
		stringBufs[i][0] &= 0x7F;
		_currentLen[i] = MIN<int>(kEditLen, strlen(stringBufs[i]));
	}

	_internalBuffer = false;
	_fullRedraw = true;
	_index = 0;
	enSelect(0);
	if (!_displayOnly) {
		_cursorPos = 0;
		_anchorPos = _currentLen[_index];
	}
	_fullRedraw = true;
}

//-----------------------------------------------------------------------

gTextBox::~gTextBox() {
	deSelect();
	_selected = 0;
	if (_undoBuffer) {
		delete[] _undoBuffer;
	}
}

void gTextBox::scroll(int8 req) {
	int16   indexReq = req;
	int16   oldIndex = _index;
	int16   visOld = (oldIndex - (_endLine - _linesPerPage));
	int16   visBase = _endLine;
	int16   visIndex;

	indexReq        = clamp(0, indexReq, kNumEditLines);
	visIndex = (indexReq - (visBase - _linesPerPage));
	if (ABS(oldIndex - indexReq) < 2) {
		if (visIndex < 0) {
			visBase--;
			visIndex++;
		} else if (visIndex >= _linesPerPage) {
			visBase++;
			visIndex--;
		}
	} else {
		while (visIndex >= _linesPerPage) {
			visBase = clamp(_linesPerPage, visBase + _linesPerPage, kNumEditLines);
			visIndex = (indexReq - (visBase - _linesPerPage));
		}
		while (visIndex < 0) {
			visBase = clamp(_linesPerPage, visBase - _linesPerPage, kNumEditLines);
			visIndex = (indexReq - (visBase - _linesPerPage));
		}
	}

	if (_endLine != visBase) {
		_fullRedraw = true;
	}
	_endLine = visBase;

	if (visIndex != visOld) {
		Rect16  textBoxExtent   = _editRect;

		// setup the _editing extent
		textBoxExtent.y = (_fontOffset * visIndex)  + _extent.y;

		setEditExtent(textBoxExtent);
		_fullRedraw = true;
	}
}

//-----------------------------------------------------------------------

void gTextBox::deSelect(bool commit) {
	if (_index >= 0 && _editing) {
		if (commit)
			commitEdit();
		else
			revertEdit();
		_editing = false;
		_fullRedraw = true;
	}
}

//-----------------------------------------------------------------------

void gTextBox::enSelect(int which) {
	scroll(which);
	_index = which;
	if (!_displayOnly) {
		prepareEdit(which);
		_editing   = true;
		_cursorPos = 0;
		_anchorPos = _currentLen[_index];
	} else {
		_hilit = true;
	}
}

//-----------------------------------------------------------------------

void gTextBox::reSelect(int which) {
	if (which != _index) {
		deSelect(false);
		draw();
		enSelect(which);
		_fullRedraw = true;
	}
}

//-----------------------------------------------------------------------
// select a nearby line of text

int gTextBox::scanExistingSelection(int index, int direction) const {
	while (!_exists[index] && (direction > 0 ? index < kNumEditLines - 1 : index > 0))
		index += direction;
	return index;
}
int8 gTextBox::existingSelection(int8 initial, int howMany) const {
	const int direction = howMany > 0 ? 1 : -1;
	int index = scanExistingSelection(initial, direction);
	if (!_exists[index])
		index = scanExistingSelection(initial, -direction);
	return _exists[index] ? index : initial;
}

void gTextBox::selectionMove(int howMany) {
	int8    newIndex;

	newIndex = clamp(0, _index + howMany, kNumEditLines - 1);
#ifndef ALLOW_BAD_LOADS
	if (_displayOnly) {
		newIndex = existingSelection(newIndex, howMany);
	}
#endif
	reSelect(newIndex);
	if (!_displayOnly) {
		_cursorPos = 0;
		_anchorPos = _currentLen[_index];
	}

	draw();

	//activate(kEventAltValue);
}


//-----------------------------------------------------------------------

void gTextBox::scrollUp() {
	selectionUp(_linesPerPage - 2);
}

//-----------------------------------------------------------------------

void gTextBox::scrollDown() {
	selectionDown(_linesPerPage - 2);
}

//-----------------------------------------------------------------------
// INPUT HANDLING

//-----------------------------------------------------------------------

bool gTextBox::pointerHit(gPanelMessage &msg) {
	Point16 pos             = msg._pickPos;
	int16 newPos;


	if (Rect16(0, 0, _extent.width, _extent.height).ptInside(pos)) {
		int8    newIndex;
		// get the position of the line
		newIndex = clamp(0, pos.y / _fontOffset, _linesPerPage - 1);
		newIndex = (_endLine - (_linesPerPage - newIndex));

		if (_index != newIndex)
			reSelect(newIndex);
		if (_editing) {
			if (_textFont) {
				newPos = WhichIChar(_textFont, (uint8 *)_fieldStrings[_index], msg._pickPos.x - 3, _currentLen[_index]);
			} else {
				newPos = WhichIChar(mainFont, (uint8 *)_fieldStrings[_index], msg._pickPos.x - 3, _currentLen[_index]);
			}
			if (msg._leftButton) {
				if (_cursorPos != newPos || _anchorPos != newPos) {
					_anchorPos = newPos;
					_cursorPos = newPos;
				}
			}
			draw();
		}
		if (!isActive()) {
			makeActive();
		}
	}
	return true; //gControl::activate( kEventMouseDown );
}



//-----------------------------------------------------------------------

//  Drag-select the text.

void gTextBox::pointerDrag(gPanelMessage &msg) {
	int16 newPos;

	if (msg._leftButton) {
		if (_textFont) {
			newPos = WhichIChar(_textFont, (uint8 *)_fieldStrings[_index], msg._pickPos.x - 3, _currentLen[_index]);
		} else {
			newPos = WhichIChar(mainFont, (uint8 *)_fieldStrings[_index], msg._pickPos.x - 3, _currentLen[_index]);
		}
		_inDrag = true;
		if (_cursorPos != newPos) {
			//if (newPos<_cursorPos)
			_cursorPos = newPos;
			//else
			//  _anchorPos = newPos ;
		}
		draw();
	}

}

//-----------------------------------------------------------------------

//  Mouse release code

void gTextBox::pointerRelease(gPanelMessage &msg) {
	if (!msg._leftButton) {
		_inDrag = false;
		draw();
	}
}

//-----------------------------------------------------------------------


bool gTextBox::tabSelect() {
	return true;
}

//-----------------------------------------------------------------------

char *gTextBox::getLine(int8 stringIndex) {
	// return the save name
	return _fieldStrings[stringIndex];
}

//-----------------------------------------------------------------------

char *gTextBox::selectedText(int &length) {
	length = ABS(_cursorPos - _anchorPos);
	return _fieldStrings[_index] + MIN(_cursorPos, _anchorPos);
}

//-----------------------------------------------------------------------
// DRAWING ROUTINES

void gTextBox::timerTick(gPanelMessage &msg) {
	handleTimerTick(gameTime);
}

//-----------------------------------------------------------------------
void gTextBox::handleTimerTick(int32 tick) {
	if (_selected && !_displayOnly && _editing && !_inDrag) {
		if (_blinkStart == 0) {
			_blinkState = 0;
			_blinkStart = tick;
			return;
		}
		if (tick - _blinkStart > kBlinkTime) {
			gPort   &port = _window._windowPort;
			SAVE_GPORT_STATE(port);                  // save pen color, etc.
			g_vm->_pointer->hide(port, _extent);              // hide mouse pointer

			port.setPenMap(port._penMap);
			port.setStyle(0);
			port.setColor(_blinkState ? kBlinkColor0 : kBlinkColor1);
			port.fillRect(_editRect.x + _blinkX - ((kBlinkWide + 1) / 2), _editRect.y + 1, kBlinkWide, _editRect.height - 1);

			g_vm->_pointer->show(port, _extent);              // show mouse pointer

			_blinkState = !_blinkState;
			_blinkStart = tick;
		}
	}
}

//-----------------------------------------------------------------------

void gTextBox::editRectFill(gPort &fillPort, gPen *pen) {
	fillPort.setPenMap(pen);
	fillPort.setStyle(0);
	fillPort.setColor(_fontColorBackHilite);
	fillPort.fillRect(0, 0, _editRect.width, _editRect.height);
}


//-----------------------------------------------------------------------

int16 gTextBox::drawSelection(gPort &tPort, int16 cPos, int16 aPos) {
	int16 cursorX, anchorX = 0, _hiliteX, _hiliteWidth;
	if (!_selected)
		return 0;
	// if panel is selected
	//  Determine the pixel position of the cursor and
	//  anchor positions.

	if (!_displayOnly) {
		if (cPos == aPos) {
			//  If it's an insertion point, then make the cursor
			//  1 pixel wide. (And blink it...)
			cursorX = TextWidth(_textFont, _fieldStrings[_index], cPos, 0);
			anchorX = cursorX + 1;
		} else {
			if (cPos == 0) {
				cursorX = 0;
			} else {
				cursorX = TextWidth(_textFont, _fieldStrings[_index], cPos, 0) + 1;
			}

			if (aPos == 0) {
				anchorX = 0;
			} else {
				anchorX = TextWidth(_textFont, _fieldStrings[_index], aPos, 0) + 1;
			}
		}

		//  Adjust the scrolling of the text string

		if (_scrollPixels > cursorX) {
			_scrollPixels = cursorX;
		} else if (_scrollPixels + (_editRect.width - 1) < cursorX) {
			_scrollPixels = cursorX - (_editRect.width - 1);
		}

		//  Adjust the cursor positions to match the scroll

		cursorX -= _scrollPixels;
		anchorX -= _scrollPixels;
#ifdef BADINTERFACE
		//  If it's a selection, then check to see if either
		//  end of the selection is after the last character,
		//  in which case, also include the blank space after
		//  the end in the highlight.

		if (cPos != aPos) {
			if (cPos == _currentLen[_index])
				cursorX = _editRect.width;
			if (aPos == _currentLen[_index])
				anchorX = _editRect.width;
		}
#endif
		_hiliteX = MIN(cursorX, anchorX);
		_hiliteWidth = MAX(cursorX, anchorX) - _hiliteX;

		tPort.setColor(_cursorColor); // draw the highlight
		tPort.fillRect(_hiliteX, 0, _hiliteWidth, _editRect.height);
	}

	return anchorX;
}

void gTextBox::drawContents() {
	int16 cPos, aPos;
	assert(_textFont);
	assert(_fontColorBack != -1);

	gPort           &port = _window._windowPort,
	                 tPort;


	cPos = MIN(_cursorPos, _anchorPos);
	aPos = MAX(_cursorPos, _anchorPos);

	//  Allocate a temporary pixel map and render into it.
	if (NewTempPort(tPort, _editRect.width, _editRect.height)) {
		int16       cursorX,
		            anchorX = 0,
		            _hiliteX,
		            _hiliteWidth,
		            kTextHeight_;


		kTextHeight_ = _fontHeight;


		if (_hilit || _editing) {
			// fill in the _editing field's background color
			editRectFill(tPort, port._penMap);
		}

		anchorX = drawSelection(tPort, cPos, aPos);

		// set up the font
		tPort.setFont(_textFont);
		tPort.setColor(_fontColorHilite);

		tPort.moveTo(-_scrollPixels, (_editRect.height - kTextHeight_ + 1) / 2);
		tPort.drawText(_fieldStrings[_index], _currentLen[_index]);

		//  Blit the pixelmap to the main screen

		port.setMode(kDrawModeMatte);
		port.bltPixels(*tPort._map, 0, 0,
		               _editRect.x + 1, _editRect.y + 1,
		               _editRect.width, _editRect.height);
		_blinkStart = 0;
		_blinkX = anchorX;

		DisposeTempPort(tPort);              // dispose of temporary pixelmap
	}
}

//-----------------------------------------------------------------------

void gTextBox::drawClipped() {
	gPort           &port = _window._windowPort;
	Rect16          rect = _window.getExtent();

#if 0
	if (!_inDrag && _cursorPos > _anchorPos) {
		int16 t = _cursorPos;
		_cursorPos = _anchorPos;
		_anchorPos = _cursorPos;
	}
#endif

	WriteStatusF(11, "Entry %d[%d] (%d:%d)", _index, _currentLen[_index], _cursorPos, _anchorPos);

	SAVE_GPORT_STATE(port);                  // save pen color, etc.
	g_vm->_pointer->hide(port, _extent);              // hide mouse pointer

	if (_fullRedraw) {
		drawAll(port, Point16(0, 0), Rect16(0, 0, rect.width, rect.height));
		_fullRedraw = false;
	}

	if (_editing) {
		drawContents();                         // draw the string
		drawTitle(kTextPosLeft);                  // draw the title
	} else if (_displayOnly && _hilit) {
		drawContents();
	} else {
		drawAll(port, Point16(0, 0), Rect16(0, 0, rect.width, rect.height));
	}

	g_vm->_pointer->show(port, _extent);              // show mouse pointer

}


//-----------------------------------------------------------------------

void gTextBox::drawAll(gPort &port,
                       const Point16 &offset,
                       const Rect16 &) {
	assert(_textFont);

	gPort   tempPort;
	Rect16  bufRect = Rect16(0, 0, 0, 0);
	int16   i;

	bufRect.width   = editBaseRect.width;
	bufRect.height  = editBaseRect.height;

	//  Allocate a temporary pixel map and render into it.
	if (NewTempPort(tempPort, bufRect.width, bufRect.height)) {
		Rect16  workRect;

		workRect = bufRect;
		workRect.x -= offset.x;
		workRect.y -= offset.y;


		if (_endLine != _oldMark  || _fullRedraw) {
			// setup the tempPort
			tempPort.setMode(kDrawModeMatte);

			// if the text is going to change
			tempPort.setColor(_fontColorBack);
			tempPort.fillRect(workRect);

			// draw as glyph
			tempPort.setMode(kDrawModeMatte);

			// pen color black
			tempPort.setColor(_fontColorFore);

			// font
			_oldFont = tempPort._font;

			tempPort.setFont(_textFont);


			for (i = (_endLine - _linesPerPage); i < _endLine; i++) {
				assert(i >= 0 && i <= kNumEditLines);

				// move to new text pos
				tempPort.moveTo(workRect.x, workRect.y);

				// pen color black
				tempPort.setColor(((i != _index) && _exists[i]) ? _fontColorFore : kTextDisable);

				// draw the text
				tempPort.drawText(_fieldStrings[i]);

				//increment the position
				workRect.y += _fontOffset;
			}


			_oldMark = _endLine;

			// reset the old font
			tempPort.setFont(_oldFont);

			//  Blit the pixelmap to the main screen

			port.setMode(kDrawModeMatte);

			port.bltPixels(*tempPort._map, 0, 0,
			               _extent.x + 1, _extent.y + 1,
			               bufRect.width, bufRect.height);

		}

		DisposeTempPort(tempPort);           // dispose of temporary pixelmap
	}
}

} // end of namespace Saga2
