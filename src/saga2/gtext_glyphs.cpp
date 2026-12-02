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
void DrawChar(gFont *font, int drawchar, int xpos, uint8 *baseline, uint8 color, uint16 destwidth) {
	short w,
		font_mod; // width of font in bytes

	uint8 *src, // start of char data
		*dst;	// start of dest row

	/*
		This code assumes that the font characters are all byte-aligned,
		and that there is no extra junk after the character in the bits
		that pad to the next byte. Also, the code currently makes no
		provision for "LoChar" or "HiChar" (i.e. there are blank table
		entries for characters 0-1f). This can be changed if desired.
	*/

	font_mod = font->rowMod;
	uint16 offset = font->charXOffset[drawchar];
	src = &font->fontdata[offset];
	dst = baseline + xpos;

	for (w = font->charWidth[drawchar]; w > 0; w -= 8) {
		uint8 *src_row, *dst_row;
		short h;

		src_row = src;
		dst_row = dst;

		for (h = font->height; h > 0; h--) {
			uint8 *b;
			uint8 s;

			b = dst_row;

			for (s = *src_row; s != 0; s <<= 1) {
				if ((s & 0x80) != 0)
					*b = color;
				++b;
			}
			src_row += font_mod;
			dst_row += destwidth;
		}

		++src;
		dst += 8;
	}
}
/*  DrawChar3x3Outline:

	This function renders a single bitmapped character into an offscreen
	buffer. The character will be "ballooned", i.e. expanded, by 1 pixel
	in each direction. It does not render the center part of the outlined
	character in a different color -- that must be done as a separate
	step.

	'drawchar' is the ascii code of the character to be drawn.

	'xpos' is the position in the buffer to draw the outline. Note that
	the first pixel of the outline may be drawn at xpos-1, since the
	outline expands in both directions.

	'baseline' is the address of the first scanline in the buffer.
	(it can actually be any scanline in the buffer if we want to
	draw the character at a different y position).
	Note that this has nothing to do with the Amiga "BASELINE" field,
	this routine always renders relative to the top of the font.

	'color' is the pixel value to render into the buffer.

	This code assumes that the font characters are all byte-aligned,
	and that there is no extra junk after the character in the bits
	that pad to the next byte. Also, the code currently makes no
	provision for "LoChar" or "HiChar" (i.e. there are blank table
	entries for characters 0-1f). This can be changed if desired.

	Note that this code does unaligned int16 writes to byte addresses,
	and will not run on an 68000 or 68010 processor. (Even with the
	speed penalty, this is still pretty fast).
*/

#define SQUARE_OUTLINES 1

static void drawOutlineBits(uint8 *dest, unsigned short bits, unsigned short firstBit,
							uint8 color) {
	while (bits) {
		if (bits & firstBit)
			*dest = color;
		++dest;
		bits <<= 1;
	}
}

void DrawChar3x3Outline(gFont *font, int drawchar, int xpos, uint8 *baseline, uint8 color,
						uint16 destwidth) {
	uint8 *d;
	short h, // font height counter
		rowmod;

	short charwidth, w; // width of character in pixels

	uint8 *chardata; // pointer to start of char data

	uint8 *src, *dst;
	unsigned short s;
	unsigned short txt1, txt2, txt3;

	//  point to the first byte of the first scanline of the source char
	uint16 offset = font->charXOffset[drawchar];
	chardata = &font->fontdata[offset];

	//  get the width of the character in pixels
	charwidth = font->charWidth[drawchar];

	//  point to the first byte of where we want to place the character
	baseline += xpos - 1;

	//  this loop goes once for each 8 pixels wide that the character is
	rowmod = font->rowMod;

	for (w = (charwidth + 7) >> 3; w > 0; w--) {
		src = chardata;
		dst = baseline;

		txt1 = txt2 = 0;

		for (h = font->height + 2; h; h--) {
			d = dst;

			txt3 = txt2;
			txt2 = txt1;
			txt1 = h > 2 ? *src : 0;

			s = txt1 | txt2 | txt3;

			s = s | (s << 1) | (s << 2);

			drawOutlineBits(d, s, 0x200, color);

			src += rowmod;
			dst += destwidth;
		}

		chardata++;
		baseline += 8;
	}
}

void DrawChar5x5Outline(gFont *font, int drawchar, int xpos, uint8 *baseline, uint8 color,
						uint16 destwidth) {
	uint8 *d;
	short h, /* font height counter              */
		rowmod;

	short charwidth, w; /* width of character in pixels     */

	uint8 *chardata; /* pointer to start of char data    */

	uint8 *src, *dst;
	unsigned short s0, s1;
	unsigned short txt[5];

	//  point to the first byte of the first scanline of the source char
	uint16 offset = font->charXOffset[drawchar];
	chardata = &font->fontdata[offset];

	//  get the width of the character in pixels
	charwidth = font->charWidth[drawchar];

	//  point to the first byte of where we want to place the character
	baseline += xpos - 2;

	//  this loop goes once for each 8 pixels wide that the character is
	rowmod = font->rowMod;

	for (w = (charwidth + 7) >> 3; w > 0; w--) {
		src = chardata;
		dst = baseline;

		txt[0] = txt[1] = txt[2] = txt[3] = txt[4] = 0;

		for (h = font->height + 4; h; h--) {
			d = dst;

			txt[4] = txt[3];
			txt[3] = txt[2];
			txt[2] = txt[1];
			txt[1] = txt[0];
			txt[0] = h > 4 ? *src : 0;

			s0 = txt[1] | txt[2] | txt[3];
			s1 = s0 | txt[0] | txt[4];

			s0 = s0 | (s0 << 1) | (s0 << 2) | (s0 << 3) | (s0 << 4);
			s0 |= (s1 << 1) | (s1 << 2) | (s1 << 3);

			drawOutlineBits(d, s0, 0x800, color);

			src += rowmod;
			dst += destwidth;
		}

		chardata++;
		baseline += 8;
	}
}

/*  A private routine to render a string of characters into a temp
	buffer.
*/

} // namespace Saga2
