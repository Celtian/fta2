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

#include "saga2/saga2.h"
#include "saga2/gdraw.h"

namespace Saga2 {

/****** gtext.cpp/GTextWrap *****************************************
*
*   NAME
*       GTextWrap -- given text buffer and pixel width, find wrap point
*
*   SYNOPSIS
*       offset = GTextWrap( font, buffer, count, width, styles );
*
*       int32 GTextWrap( gFont *, char *, uint16 &, uint16, int16 );
*
*   FUNCTION
*       This function finds the point in a text buffer that text
*       wrapping would have to occur given the indicated pixel width.
*       Linefeeds are considered implied wrap points. Tabs are not
*       expanded.
*
*   INPUTS
*       font    a gFont that the text will be rendered in.
*       buffer  a NULL-terminated text buffer.
*       count   reference to variable to store count of characters
*               to render before wrap point.
*       width   width in pixels to wrap point.
*       styles  possible text styles.
*
*   RESULT
*       offset  amount to add to buffer for next call to GTextWrap,
*               or -1 if the NULL-terminator was reached.
*
**********************************************************************
*/
int32 GTextWrap(gFont *font, char *mark, uint16 &count, uint16 width, int16 styles) {
	char *text = mark;
	char *atext;
	uint16 pixlen;
	int aTextIndex = 0;

	if (!strchr(text, '\n')) {
		count = strlen(text);
		pixlen = TextWidth(font, text, count, styles);
		if (pixlen <= width)
			return -1;
	}

	atext = text;
	while (1) {
		Native::String s = atext;

		int nTextIndex = aTextIndex + s.findFirstOf(' ');
		int lTextIndex = aTextIndex + s.findFirstOf('\n');

		if (!s.contains(' ') || (s.contains('\n') && lTextIndex < nTextIndex)) {
			pixlen = TextWidth(font, text, lTextIndex, styles);
			if (pixlen <= width) {
				count = lTextIndex;
				return count + 1;
			}

			if (!s.contains(' ') && atext == text)
				break;
			if (!s.contains(' ')) {
				count = aTextIndex - 1;
				return count + 1;
			}
		}

		pixlen = TextWidth(font, text, nTextIndex, styles);
		if (pixlen > width) {
			if (atext == text)
				break;

			count = aTextIndex - 1;
			return count + 1;
		}

		atext = text + nTextIndex + 1;
		aTextIndex = nTextIndex + 1;
	}

	if (atext != text) {
		count = aTextIndex - 1;
		return count + 1;
	}
	// The current text has no spaces and does not fit.
	count = strlen(text);
	while (--count) {
		pixlen = TextWidth(font, text, count, styles);
		if (pixlen <= width)
			return count;
	}

	return -1;
}

} // end of namespace Saga2
