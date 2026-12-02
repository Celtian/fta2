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
#include "saga2/vdraw.h"
#include "saga2/blitters.h"

namespace Saga2 {

vDisplayPage *drawPage;

void gDisplayPort::fillRect(const Rect16 r) {
	Rect16          sect;

	sect = intersect(_clip, r);           // intersect with clip rect
	sect.x += _origin.x;                     // apply origin translate
	sect.y += _origin.y;

	if (!sect.empty()) {                    // if result is non-empty
		if (_drawMode == kDrawModeComplement) // Complement drawing mode
			_protoPage.invertRect(sect, _fgPen);
		else
			_protoPage.fillRect(sect, _fgPen);     // regular drawing mode
	}
}

//  movePixels

void gDisplayPort::bltPixels(
    const gPixelMap       &src,
    int             src_x,
    int             src_y,
    int             dst_x,
    int             dst_y,
    int             width,
    int             height) {
	Rect16          r = Rect16(dst_x, dst_y, width, height),
	                sect;
	uint8           *src_line;

	if (_clip.empty())
		_clip = Rect16(0, 0, _map->_size.x, _map->_size.y);
	sect = intersect(_clip, r);

	if (!sect.empty()) {                        // if result is non-empty
		src_x += sect.x - r.x;
		src_y += sect.y - r.y;

		src_line = src._data + src_y * src._size.x + src_x;

		sect.x += _origin.x;
		sect.y += _origin.y;

		switch (_drawMode) {
		case kDrawModeMatte:                     // use transparency
			_protoPage.writeTransPixels(sect, src_line, src._size.x);
			break;
		case kDrawModeReplace:                   // don't use transparency
			_protoPage.writePixels(sect, src_line, src._size.x);
			break;
		case kDrawModeColor:                     // solid color, use transparency
			_protoPage.writeColorPixels(sect, src_line, src._size.x, _fgPen);
			break;
		case kDrawModeComplement:                // blit in complement mode
			_protoPage.writeComplementPixels(sect, src_line, src._size.x, _fgPen);
			break;
		default:
			error("bltPixels: Unknown drawMode: %d", _drawMode);
		}
	}
}

void gDisplayPort::scrollPixels(
    const Rect16    r,                      // area to scroll
    int             dx,                     // amount to scroll by
    int             dy) {
	Rect16          sect;

	if (dx == 0 && dy == 0)        // quit of nothing to do
		return;

	sect = intersect(_clip, r);           // apply cliping rect

	if (!sect.empty()) {                    // if result is non-empty
		Rect16      srcRect,
		            dstRect;
		gPixelMap   tempMap;

		sect.x += _origin.x;
		sect.y += _origin.y;
		srcRect = dstRect = sect;           // make copies of rect

		if (dx > 0) {
			dstRect.x += dx;
			srcRect.width = dstRect.width -= dx;
		} else {
			srcRect.x -= dx;
			srcRect.width = dstRect.width += dx;
		}

		if (dy > 0) {
			dstRect.y += dy;
			srcRect.height = dstRect.height -= dy;
		} else {
			srcRect.y -= dy;
			srcRect.height = dstRect.height += dy;
		}

		//  Quit if all data is completely scrolled off

		if (srcRect.width <= 0 || srcRect.height <= 0)
			return;

		//  Allocate temp map to hold scrolled pixels

		tempMap._size.x = srcRect.width;
		tempMap._size.y = srcRect.height;
		tempMap._data = (uint8 *)malloc(tempMap.bytes());

		//  Blit scrolled pixels to system ram and back to SVGA

		_protoPage.readPixels(srcRect, tempMap._data, tempMap._size.x);
		_protoPage.writePixels(dstRect, tempMap._data, tempMap._size.x);

		//  dispose of temp pixel map

		free(tempMap._data);
	}
}

//  Bresenham line-drawing functions

void gDisplayPort::line(int16 x1, int16 y1, int16 x2, int16 y2) {
	warning("STUB: gDisplayPort::line()");
}

void vDisplayPage::fillRect(Rect16 r, uint8 color) {
	Native::Rect rect(r.x, r.y, r.x + r.width, r.y + r.height);
	g_platform->fillScreen(rect, color);
}

void vDisplayPage::invertRect(Rect16 r, uint8 color) {
}

void vDisplayPage::writePixels(Rect16 r, uint8 *pixPtr, uint16 pixMod) {
	g_platform->copyRectToScreen(pixPtr, pixMod, r.x, r.y, r.width, r.height);
}

void vDisplayPage::writeTransPixels(Rect16 r, uint8 *pixPtr, uint16 pixMod) {
	Native::Surface *surf = g_platform->lockScreen();

	_BltPixelsT(pixPtr, pixMod, (byte *)surf->getBasePtr(r.x, r.y), surf->pitch, r.width, r.height );

	g_platform->unlockScreen();
}

void vDisplayPage::readPixels(Rect16 &r, uint8 *pixPtr, uint16 pixMod) {
	warning("STUB: vWDisplayPage::readPixels()");
}

//  Function to quickly transfer pixels from an off-screen
//  buffer to a rectangle on the SVGA display;
void vDisplayPage::writeColorPixels(Rect16 r, uint8 *pixPtr, uint16 pixMod, uint8 color) {
	warning("STUB: writeColorPixels");
	writePixels(r, pixPtr, pixMod);
}

//  Function to quickly transfer pixels from an off-screen
//  buffer to a rectangle on the SVGA display;
void vDisplayPage::writeComplementPixels(Rect16 r, uint8 *pixPtr, uint16 pixMod, uint8 color) {
	warning("STUB: writeComplementPixels");
	writePixels(r, pixPtr, pixMod);
}

} // end of namespace Saga2
