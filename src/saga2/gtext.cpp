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
#include "saga2/gtext_internal.h"

namespace Saga2 {

#define textStyleBar    (kTextStyleUnderBar|kTextStyleHiLiteBar)

/* ============================================================================ *
                            Text Blitting Routines
 * ============================================================================ */

/*  Notes:

    These functions attempt to render planar fonts onto a chunky bitmap.

    All non-pointer variables are 16 bits or less. (I don't know how
    big pointers need to be).
*/

/*  DrawChar: This function renders a single bitmapped character
    into an offscreen buffer.

    'drawchar' is the ascii code of the character to be drawn.

    'xpos' is the position in the buffer to draw the outline.

    'baseline' is the address of the first scanline in the buffer.
    (it can actually be any scanline in the buffer if we want to
    draw the character at a different y position).
    Note that this has nothing to do with the Amiga "BASELINE" field,
    this routine always renders relative to the top of the font.

    'color' is the pixel value to render into the buffer.

    Note that this code does unaligned int16 writes to byte addresses,
    and will not run on an 68000 or 68010 processor.
*/

using GlyphDrawer = void (*)(gFont *, int, int, uint8 *, uint8, uint16);
struct GlyphRun {
	gFont *font;
	int16 spacing;
	uint8 *buffer;
	uint16 stride;
	uint8 pen;
};
static void drawGlyphRun(const char *text, int16 length, int16 x, GlyphRun run, GlyphDrawer draw) {
	for (int16 i = 0; i < length; ++i) {
		const uint8 ch = *text++;
		x += run.font->charKern[ch];
		draw(run.font, ch, x, run.buffer, run.pen, run.stride);
		x += run.font->charSpace[ch] + run.spacing;
	}
}
void gPort::drawStringShadow(const char *str, int16 len, int xpos, uint8 *buffer, uint16 drowMod) {
	if (!(_textStyles & kTextStyleShadow))
		return;
	GlyphDrawer draw = DrawChar;
	if (_textStyles & kTextStyleOutline)
		draw = DrawChar3x3Outline;
	else if (_textStyles & kTextStyleThickOutline)
		draw = DrawChar5x5Outline;
	else
		buffer += drowMod;
	drawGlyphRun(str, len, xpos - 1, {_font, _textSpacing, buffer, drowMod, _shPen}, draw);
}

void gPort::drawStringChars(const char *str, // string to draw
							int16 len,		 // length of string
							gPixelMap &dest,
							int xpos,	// x position to draw it
							int ypos) { // y position to draw it
	const char *s;						// pointer to string
	uint8 drawchar;						// char to draw
	int16 x;							// current x position
	uint8 *buffer,						// buffer to render to
		*uBuffer;						// underline buffer
	uint16 drowMod = dest._size.x;		// row modulus of dest
	int16 i;							// loop index
	uint8 underbar = (_textStyles & textStyleBar) != 0;
	bool underscore;
	int16 underPos;

	// the address to start rendering pixels to.

	underPos = _font->baseLine + 2;
	if (underPos > _font->height)
		underPos = _font->height;
	buffer = dest._data + (ypos * drowMod);
	uBuffer = buffer + (underPos * drowMod);

	// draw drop-shadow, if any

	drawStringShadow(str, len, xpos, buffer, drowMod);

	// draw outline, if any

	if (_textStyles & kTextStyleOutline)
		drawGlyphRun(str, len, xpos, {_font, _textSpacing, buffer - drowMod, drowMod, _olPen},
					 DrawChar3x3Outline);
	else if (_textStyles & kTextStyleThickOutline)
		drawGlyphRun(str, len, xpos, {_font, _textSpacing, buffer - drowMod * 2, drowMod, _olPen},
					 DrawChar5x5Outline);

	// draw inner part

	x = xpos;
	s = str;
	underscore = _textStyles & kTextStyleUnderScore ? true : false;

	for (i = 0; i < len; i++) {
		int16       last_x = x;
		uint8       color = _fgPen;

		drawchar = *s++;                // draw thick drop shadow
		if (drawchar == '_' && underbar) {
			len--;
			drawchar = *s++;
			if (_textStyles & kTextStyleUnderBar)
				underscore = true;
			if (_textStyles & kTextStyleHiLiteBar)
				color = _bgPen;
		}
		x += _font->charKern[drawchar];
		DrawChar(_font, drawchar, x, buffer, color, drowMod);
		x += _font->charSpace[drawchar] + _textSpacing;

		if (underscore) {               // draw underscore
			uint8   *put = uBuffer + last_x;
			int16   width = x - last_x;

			while (width-- > 0) {
				*put++ = color;
			}

			if (!(_textStyles & kTextStyleUnderScore))
				underscore = false;
		}
	}
}

//  Draws a string clipped to the current clipping rectangle.
//  Note that if several clipping rectangles were to be used,
//  we would probably do this differently...

static void slantTextRow(gPixelMap &tempMap, int k, int shift) {
	if (shift < 0) {
		uint8 *dest = tempMap._data + k * tempMap._size.x, *src = dest - shift;
		int j;

		for (j = 0; j < tempMap._size.x + shift; j++) {
			*dest++ = *src++;
		}
		for (; j < tempMap._size.x; j++) {
			*dest++ = 0;
		}
	} else if (shift > 0) {
		uint8 *dest = tempMap._data + (k + 1) * tempMap._size.x, *src = dest - shift;
		int j;

		for (j = 0; j < tempMap._size.x - shift; j++) {
			*--dest = *--src;
		}
		for (; j < tempMap._size.x; j++) {
			*--dest = 0;
		}
	}
}

static void slantTextBitmap(gPixelMap &tempMap, const gFont *font, uint16 style) {
	if (!(style & kTextStyleItalics))
		return;

	int n = (font->height - font->baseLine - 1) / 2;
	int shift = (n > 0 ? n : 0);
	int flag = (font->height - font->baseLine - 1) & 1;

	shift = -shift;

	for (int k = font->height - 1; k >= 0; k--) {
		slantTextRow(tempMap, k, shift);

		flag ^= 1;
		if (flag)
			shift++;
	}
}

void gPort::applyTextStyles(gPixelMap &tempMap, int16 &xoff, int16 &yoff, int &xpos, int &ypos) {
	//  Adjust the size and positioning of the temp map due
	//  to text style effects.

	if (_textStyles & kTextStyleOutline) {
		xoff = yoff = 1;
		xpos--;
		ypos--;
		tempMap._size.x += 2;
		tempMap._size.y += 2;
	} else if (_textStyles & kTextStyleThickOutline) {
		xoff = yoff = 2;
		xpos -= 2;
		ypos -= 2;
		tempMap._size.x += 4;
		tempMap._size.y += 4;
	}

	if (_textStyles & (kTextStyleShadow | kTextStyleUnderScore | kTextStyleUnderBar)) {
		tempMap._size.x += 1;
		tempMap._size.y += 1;
	}

	if (_textStyles & kTextStyleItalics) {
		int n = (_font->height - _font->baseLine - 1) / 2;

		if (n > 0)
			xpos += n;
		tempMap._size.x += tempMap._size.y / 2;
	}
}

static int16 clippedGlyphWidth(const gFont &font, uint8 character, int16 spacing) {
	return font.charKern[character] + font.charSpace[character] + spacing;
}

int16 gPort::drawClippedString(
    const char      *s,                     // string to draw
    int16           len,                    // length of string
    int             xpos,                   // x position to draw it
    int             ypos) {                 // y position to draw it
	int16           clipWidth = 0,          // width of clipped string
	                clipLen;                // chars to draw
	gPixelMap       tempMap;                // temp buffer for text
	uint8           underbar = (_textStyles & textStyleBar) != 0;
	int16           xoff = 0,               // offset for outlines
	                yoff = 0;               // offset for outlines
	int16           penMove = 0;            // keep track of pen movement

	//  First, we want to avoid rendering any characters to the
	//  left of the clipping rectangle. Scan the string until
	//  we find a character that is not completely to the left
	//  of the clip.

	while (len > 0) {
		int16       drawchar = (uint8)*s,
		            charwidth;

		if (drawchar == '_' && underbar) {
			drawchar = (uint8)s[1];
			charwidth = clippedGlyphWidth(*_font, drawchar, _textSpacing);

			if (xpos + charwidth >= _clip.x)
				break;
			s++;
		} else {
			charwidth = clippedGlyphWidth(*_font, drawchar, _textSpacing);
			if (xpos + charwidth >= _clip.x)
				break;
		}

		s++;
		len--;
		xpos += charwidth;
		penMove += charwidth;
	}

	//  Now, we also want to only draw that portion of the string
	//  that actually appears in the clip, so scan the rest of the
	//  string until we find a character who's left edge is past
	//  the right edge of the clip.

	for (clipLen = 0; clipLen < len; clipLen++) {
		int16       drawchar = (uint8)s[clipLen];

		if (drawchar == '_' && underbar)
			continue;

		clipWidth += _font->charKern[drawchar]
		             + _font->charSpace[drawchar] + _textSpacing;

		if (xpos > _clip.x + _clip.width)
			break;
	}

	//  Handle special case of negative kern value of 1st character

	if (_font->charKern[(byte)s[0]] < 0) {
		int16       kern = - _font->charKern[(byte)s[0]];

		clipWidth += kern;              // increase size of map to render
		xoff += kern;                   // offset text into map right
		xpos -= kern;                   // offset map into port left
	}

	//  Set up a temporary bitmap to hold the string.

	tempMap._size.x = clipWidth;
	tempMap._size.y = _font->height;

	applyTextStyles(tempMap, xoff, yoff, xpos, ypos);

	//  Allocate a temporary bitmap

	if (tempMap.bytes() == 0)
		return 0;
	tempMap._data = (uint8 *)malloc(tempMap.bytes());
	if (tempMap._data != nullptr) {
		//  Fill the buffer with background pen if we're
		//  not doing a transparent blit.

		memset(tempMap._data,
		       (_drawMode == kDrawModeReplace) ? _bgPen : 0,
		       tempMap.bytes());

		//  Draw the characters into the buffer

		drawStringChars(s, clipLen, tempMap, xoff, yoff);

		//  apply slant if italics

		slantTextBitmap(tempMap, _font, _textStyles);

		//  blit the temp buffer onto the screen.

		bltPixels(tempMap, 0, 0,
		          xpos, ypos,
		          tempMap._size.x, tempMap._size.y);

		free(tempMap._data);
	}

	//  Now, we still need to scan the rest of the string
	//  so that we can move the pen position by the right amount.

//	penMove += clipWidth;
	for (clipLen = 0; clipLen < len; clipLen++) {
		int16       drawchar = (uint8)s[clipLen];

		if (drawchar == '_' && underbar)
			continue;

		penMove += _font->charKern[drawchar]
		           + _font->charSpace[drawchar] + _textSpacing;
	}

	return penMove;
}

/********* gtext.cpp/gPort::drawText *********************************
*
*   NAME
*       gPort::drawText -- draw a text string into a gPort
*
*   SYNOPSIS
*       port.drawText( str, length );
*
*       void gPort::drawText( char *, int16 = -1 );
*
*   FUNCTION
*       This function draws a string of text at the current pen
*       position in the current pen color. The pen position is
*       updated to the end of the text.
*
*       The text will be positioned such that the top-left corner
*       of the first character will be at the pen position.
*
*   INPUTS
*       str         A string of characters.
*
*       length      [Optional parameter] If supplied, it indicates
*                   the length of the string; Otherwise, strlen()
*                   is used.
*
*   RESULT
*       none
*
*   SEE ALSO
*       gPort class
*
**********************************************************************
*/
void gPort::drawText(
    const char      *str,                   /* string to draw               */
    int16           length) {
	if (length < 0)
		length = strlen(str);

	if (length > 0)
		_penPos.x += drawClippedString(str, length, _penPos.x, _penPos.y);
}

/********* gtext.cpp/gPort::drawTextInBox *********************************
*
*   NAME
*       gPort::drawTextInBox -- draw text within a box
*
*   SYNOPSIS
*       port.drawTextInBox( str, len, rect, pos, borderSpace );
*
*       void gPort::drawTextInBox( char *, int16, const Rect16 &,
*       /c/ int16, Point16 );
*
*   FUNCTION
*       This function can draw a text string centered or justified
*       within a rectangular area, and clipped to that area as well.
*       The text string is drawn in the current pen color, and with
*       the current draw mode.
*
*   INPUTS
*       str         The text to draw.
*
*       len         The length of the string or -1 to indicate a
*                   null-terminated string.
*
*       rect        The rectangle to draw the text within.
*
*       pos         How to position the text string within the
*                   rectangle. The default (0) is to center the
*                   string both horizontally and vertically; However,
*                   the following flags will modify this:
*
*       /i/         kTextPosLeft -- draw text left-justified.
*
*       /i/         kTextPosRight -- draw text right-justified.
*
*       /i/         kTextPosHigh -- draw text flush with top edge.
*
*       /i/         kTextPosLow -- draw text flush with bottom edge.
*
*       borderSpace A Point16 object, which indicates how much space
*                   (in both x and y) to place between the text and
*                   the border when the text is justified to a
*                   particular edge. Does not apply when text is centered.
*
*   RESULT
*       none
*
*   SEE ALSO
*       gPort class
*
**********************************************************************
*/
void gPort::drawTextInBox(
    const char      *str,
    int16           length,
    const Rect16    &r,
    int16           pos,
    Point16         borders) {
	int16           height, width;
	int16           x, y;
	Rect16          newClip,
	                saveClip = _clip;

	if (!_font)
		return;

	height = _font->height;
	width  = TextWidth(_font, str, length, _textStyles);

	if (_textStyles & (kTextStyleUnderScore | kTextStyleUnderBar)) {
		if (_font->baseLine + 2 >= _font->height)
			height++;
	}

	//  Calculate x position of text string

	if (pos & kTextPosLeft)
		x = r.x + borders.x;
	else if (pos & kTextPosRight)
		x = r.x + r.width - width - borders.x;
	else
		x = r.x + (r.width - width) / 2;

	//  Calculate y position of text string

	if (pos & kTextPosHigh)
		y = r.y + borders.y;
	else if (pos & kTextPosLow)
		y = r.y + r.height - height - borders.y;
	else
		y = r.y + (r.height - height) / 2;

	//  Calculate clipping region

	_clip = intersect(_clip, r);

	//  Draw the text

	moveTo(x, y);
	drawText(str, length);

	//  Restore the clipping region

	_clip = saveClip;
}

//  Attach to gFont?

/********* gtext.cpp/TextWidth ***************************************
*
*   NAME
*       TextWidth -- returns length of text string in pixels
*
*   SYNOPSIS
*       width = TextWidth( font, str, len, styles );
*
*

int16 TextWidth( gFont *, char *, int16, int16 );
*
*   FUNCTION
*       This function computes the length of a text string in pixels
*       for a given font and text style.
*
*   INPUTS
*       font        The text font of the text.
*
*       str         The text string to measure.
*
*       len         The length of the string, or -1 to use strlen()
*
*       styles      The text rendering style (see gPort::setStyle).
*                   0 = normal.
*
*   RESULT
*       The width of the text.
*
**********************************************************************
*/
static void addTextStyleWidth(int16 &count, gFont *font, int16 styles) {
	if (styles & kTextStyleItalics) {
		count += (font->baseLine + 1) / 2 + (font->height - font->baseLine - 1) / 2;
	}
	if (styles & kTextStyleOutline)
		count += 2;
	else if (styles & kTextStyleThickOutline)
		count += 4;
	if (styles & kTextStyleShadow)
		count += 1;
}

int16 TextWidth(gFont *font, const char *s, int16 length, int16 styles) {
	font = Native::localizedFont(font, Native::language());
	int16           count = 0;

	if (length < 0)
		length = strlen(s);

	while (length--) {
		uint8       chr = *s++;

		if (chr == '_' && (styles & textStyleBar))
			continue;

		count += font->charKern[chr] + font->charSpace[chr];
	}

	addTextStyleWidth(count, font, styles);

	return count;
}

//  Searches for the insertion point between chars under the cursor

/********* gtext.cpp/WhichIChar **************************************
*
*   NAME
*       WhichIChar -- search for insertion point between characters
*
*   SYNOPSIS
*       charNum = WhichIChar( font, str, pick, maxLen );
*
*       int16 WhichIChar( gFont *, uint8 *, int16, int16 );
*
*   FUNCTION
*       This function is used by the gTextBox class to select
*       the position of the insertion point when the text box
*       is clicked on. It computes the width of each character
*       in the string (as it would be rendered
*       on the screen) and determines which two characters the
*       pick position would fall between, in other words it finds
*       the nearest insertion point between characters.
*
*   INPUTS
*       font        The font to use in the character-width calculation.
*
*       str         The string to search.
*
*       pick        The pick position, relative to the start of the string.
*
*       maxLen      The length of the string.
*
*   RESULT
*       The index of the selected character.
*
**********************************************************************
*/
int16 WhichIChar(gFont *font, uint8 *s, int16 length, int16 maxLen) {
	int16           count = 0;

	if (maxLen == -1)
		maxLen = strlen((char *)s);

	for (count = 0; count < maxLen; count++) {
		uint8       chr = *s++;
		int16       width;

		width = font->charKern[chr] + font->charSpace[chr];

		if (length < width / 2)
			break;
		length -= width;
	}
	return count;
}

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
