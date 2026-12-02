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
#include "platform/saves.h"

#include "saga2/saga2.h"
#include "saga2/intrface.h"
#include "saga2/grequest.h"
#include "saga2/gtextbox.h"
#include "saga2/saveload.h"
#include "saga2/script.h"

#include "saga2/uidialog.h"
#include "saga2/document.h"
#include "saga2/tilemode.h"
#include "saga2/display.h"
#include "saga2/uitext.h"
#include "saga2/vpal.h"
#include "saga2/palette.h"

#include "saga2/fontlib.h"
#include "platform/diagnostics.h"

namespace Saga2 {

extern void playMemSound(uint32 sound);

extern BackWindow *mainWindow;
APPFUNC(cmdDialogQuit);
/* ===================================================================== *
   Placard thingus
 * ===================================================================== */

CPlacardWindow::CPlacardWindow(const Rect16 &r, uint16 ident, AppFunc *cmd, char *windowText,
							   textPallete &pal, gFont *font)
	: ModalWindow(r, ident, cmd) {
	_textPal = pal;
	_textFont = font;

	positionText(windowText, Rect16(0, 0, r.width, r.height));
}

static void centerPlacardLines(Point16 *positions, char **strings, int16 &count, gFont *font,
							   const Rect16 &area) {
	int16 fontHeight = font->height;
	int16 yPos = area.y + ((area.height - count * fontHeight) >> 1);
	yPos = MAX(yPos, area.y);
	int16 maxY = area.y + area.height - fontHeight;
	for (int16 i = 0; i < count; i++, yPos += fontHeight) {
		if (yPos < maxY) {
			positions[i].y = yPos;
			positions[i].x = area.x + ((area.width - TextWidth(font, strings[i], -1, 0)) >> 1);
		} else
			count = i;
	}
}

struct PlacardLines {
	char **strings;
	int16 count;
	int maxLines;
};
static void checkPlacardLines(const char *windowText, PlacardLines lines, gFont *font,
							  const Rect16 &textArea) {
	const auto [strings, count, maxLines] = lines;
	const int16 fontHeight = font->height;
	if (Native::language() != Native::Language::English) {
		int lines = 1;
		for (const char *p = windowText; *p; ++p)
			if (*p == '\n')
				++lines;
		if (lines > maxLines || lines * fontHeight + 2 > textArea.height - 12)
			Native::reportTextOverflow("placard block", textArea.width, lines * fontHeight + 2,
									   textArea.width, textArea.height - 12);
		for (int i = 0; i < count; ++i)
			Native::checkTextFit(strings[i], font, textArea.width - 12, fontHeight + 2,
								 kTextStyleOutline, "placard line");
	}
}

void CPlacardWindow::positionText(char *windowText, const Rect16 &textArea) {
	if (!windowText) {
		_titleCount = 0;
		return;
	}
	int16 i, yPos, maxY;

	int16 fontHeight = _textFont->height;

	// make a copy of the window text string
	if (Native::language() != Native::Language::English && strlen(windowText) >= sizeof(_titleBuf))
		Native::reportTextOverflow("placard buffer", strlen(windowText), 1, sizeof(_titleBuf) - 1,
								   1);
	Native::sprintf_s(_titleBuf, "%s", windowText);

	//  break up the title text string
	_titleCount = SplitString(_titleBuf, _titleStrings, kMaxLines, '\n');
	checkPlacardLines(windowText, {_titleStrings, _titleCount, kMaxLines}, _textFont, textArea);

	centerPlacardLines(_titlePos, _titleStrings, _titleCount, _textFont, textArea);
}

int16 CPlacardWindow::SplitString(char *text, char *textStart[], int16 maxStrings, char delimiter) {
	int16 count;

	for (count = 0; count < maxStrings;) {
		textStart[count++] = text;
		if ((text = strchr(text, delimiter)) == nullptr)
			break;
		*text++ = '\0';
	}
	return count;
}

// just exit if the user hit the screen.
bool CPlacardWindow::pointerHit(gPanelMessage &) {
	gWindow *win;
	requestInfo *ri;

	win = getWindow(); // get the window pointer
	ri = win ? (requestInfo *)win->_userData : nullptr;

	if (ri) {
		ri->running = 0;
		ri->result = _id;
	}

	// activate( kEventMouseDown );
	return true;
}

void CPlacardWindow::drawClipped(gPort &port, const Point16 &offset, const Rect16 &r) {
	if (!_extent.overlap(r))
		return;

	// do background drawing first...
	ModalWindow::drawClipped(port, offset, r);

	int16 i;
	Point16 origin;
	Rect16 rect;

	SAVE_GPORT_STATE(port);

	origin.x = _extent.x - offset.x;
	origin.y = _extent.y - offset.y;

	rect.x = origin.x;
	rect.y = origin.y;
	rect.width = _extent.width;
	rect.height = _extent.height;

	for (i = 0; i < _titleCount; i++) {
		Point16 textPos = origin + _titlePos[i];

		writePlaqTextPos(port, textPos, _textFont, 0, _textPal, false, _titleStrings[i]);
	}
}

CPlacardPanel::CPlacardPanel(gPanelList &gpl, const Rect16 &r, const char *t, gFont *f, int16 i,
							 textPallete &p, int16 i2, AppFunc *cmd)
	: CPlaqText(gpl, r, t, f, i, p, i2, cmd) {

	positionText(t, Rect16(0, 0, r.width, r.height));
}

void CPlacardPanel::positionText(const char *windowText, const Rect16 &textArea) {
	windowText = Native::ui(windowText);
	if (!windowText) {
		_titleCount = 0;
		return;
	}
	int16 i, yPos, maxY;

	int16 fontHeight = _buttonFont->height;

	// make a copy of the window text string
	if (Native::language() != Native::Language::English && strlen(windowText) >= sizeof(_titleBuf))
		Native::reportTextOverflow("message buffer", strlen(windowText), 1, sizeof(_titleBuf) - 1,
								   1);
	Native::sprintf_s(_titleBuf, "%s", windowText);

	//  break up the title text string
	_titleCount = SplitString(_titleBuf, _titleStrings, kMaxLines, '\n');
	checkPlacardLines(windowText, {_titleStrings, _titleCount, kMaxLines}, _buttonFont, textArea);

	centerPlacardLines(_titlePos, _titleStrings, _titleCount, _buttonFont, textArea);
}

int16 CPlacardPanel::SplitString(char *text, char *textStart[], int16 maxStrings, char delimiter) {
	int16 count;

	for (count = 0; count < maxStrings;) {
		textStart[count++] = text;
		if ((text = strchr(text, delimiter)) == nullptr)
			break;
		*text++ = '\0';
	}
	return count;
}

void CPlacardPanel::drawClipped(gPort &port, const Point16 &offset, const Rect16 &r) {
	if (!_extent.overlap(r))
		return;

	// do background drawing first...
	int16 i;
	Point16 origin;
	Rect16 rect;

	SAVE_GPORT_STATE(port);

	origin.x = _extent.x - offset.x;
	origin.y = _extent.y - offset.y;

	rect.x = origin.x;
	rect.y = origin.y;
	rect.width = _extent.width;
	rect.height = _extent.height;

	for (i = 0; i < _titleCount; i++) {
		Point16 textPos = origin + _titlePos[i];

		writePlaqTextPos(port, textPos, _buttonFont, 0, _textFacePal, false, _titleStrings[i]);
	}
}

void placardWindow(int8 type, char *text) {

	Rect16 plaqRectWood = Rect16((640 - 238) / 2, (480 - 145) / 3, 238, 145);

	Rect16 plaqRectStone = Rect16((640 - 236) / 2, (480 - 143) / 3, 236, 143);

	Rect16 plaqRectBrass = Rect16((640 - 274) / 2, (480 - 145) / 3, 274, 145);

	// decoration information
	WindowDecoration plaqDecWood[1] = {WindowDecoration(plaqRectWood, 0)};

	WindowDecoration plaqDecStone[1] = {WindowDecoration(plaqRectStone, 1)};

	WindowDecoration plaqDecBrass[2] = {WindowDecoration(plaqRectBrass, 2),
										WindowDecoration(plaqRectBrass, 2)};

	// used to hold the coloration of the text for a give type
	textPallete pal;

	// requester info struct
	requestInfo rInfo;

	rInfo.result = -1;
	rInfo.running = true;

	// point to the modal window
	CPlacardWindow *win;

	// resource handle
	hResContext *resContext;

	// init the resource context handle
	resContext = resFile->newContext(MKTAG('I', 'M', 'A', 'G'), "Placard resources");

	// do type related assignments
	switch (type) {
	case WOOD_TYPE:

		// set wood text inlay color
		pal.set(62, 64, 67, 11, 23, 17);

		// create the window
		win = new CPlacardWindow(plaqRectWood, 0, nullptr, text, pal, &Plate18Font);

		// setup the background imagery
		win->setDecorations(plaqDecWood, ARRAYSIZE(plaqDecWood), resContext, 'P', 'L', 'Q');

		break;

	case STONE_TYPE:

		// set stone text inlay color
		pal.set(16, 12, 18, 11, 23, 0x78);

		// create the window
		win = new CPlacardWindow(plaqRectStone, 0, nullptr, text, pal, &Plate18Font);

		// setup the background imagery
		win->setDecorations(plaqDecStone, ARRAYSIZE(plaqDecStone), resContext, 'P', 'L', 'Q');

		break;

	case BRASS_TYPE:

		// set brass text inlay color
		pal.set(89, 93, 95, 11, 23, 0x76);

		// create the window
		win = new CPlacardWindow(plaqRectBrass, 0, nullptr, text, pal, &Plate18Font);

		// setup the background imagery
		win->setDecorations(plaqDecBrass, ARRAYSIZE(plaqDecBrass), resContext, 'P', 'L', 'Q');

		break;

	default:
		error("Unhandled placard type %d", type);
		break;
	}

	win->_userData = &rInfo;
	win->open();

	EventLoop(rInfo.running, true);

	// remove the window all attatched controls
	delete win;

	// remove the resource handle
	if (resContext)
		resFile->disposeContext(resContext);

	// replace the damaged area
	mainWindow->invalidate(&plaqRectBrass); // brass just happens to be the largest rect....

	// return the result code
	// return rInfo.result;
}

} // namespace Saga2
