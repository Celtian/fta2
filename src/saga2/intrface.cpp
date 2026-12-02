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
#include "saga2/detection.h"
#include "saga2/blitters.h"
#include "saga2/objects.h"
#include "saga2/contain.h"
#include "saga2/interface_internal.h"
#include "saga2/interface_effects.h"
#include "saga2/grabinfo.h"
#include "saga2/uidialog.h"
#include "saga2/motion.h"
#include "saga2/enchant.h"
#include "saga2/display.h"
#include "saga2/localize.h"
#include "saga2/imagcach.h"
#include "saga2/fontlib.h"
#include "saga2/uimetrcs.h"
#include "saga2/setup.h"
#include "saga2/sprite.h"

namespace Saga2 {

/* ===================================================================== *
   External delarations
 * ===================================================================== */
extern ReadyContainerView   *TrioCviews[kNumViews];
extern ReadyContainerView   *indivCviewTop, *indivCviewBot;
extern gPanelList           *trioControls, *indivControls;
extern gPanelList           *playControls;
extern const uint32         imageGroupID;
extern gPanelList           *tileControls;
extern BackWindow           *mainWindow;
extern uint8                fixedColors[16];


/* ===================================================================== *
   Classes
 * ===================================================================== */

//	Private subclass of GfxCompImage for armor display

/* ===================================================================== *
   Imports
 * ===================================================================== */

// external appfuncs
APPFUNC(cmdBrain);

/* ===================================================================== *
   User interface application functions
 * ===================================================================== */
APPFUNC(cmdPortrait);
APPFUNC(cmdAggressive);
//APPFUNC( cmdJump );
APPFUNC(cmdArmor);
APPFUNC(cmdCenter);
APPFUNC(cmdBand);
APPFUNC(cmdOptions);
APPFUNC(cmdBroChange);
APPFUNC(cmdHealthStar);
APPFUNC(cmdMassInd);
APPFUNC(cmdBulkInd);
APPFUNC(cmdManaInd);

/* ===================================================================== *
   User control metrics
 * ===================================================================== */

// position arrays for all _buttons on the individual panels
static const StaticRect topBox[kNumButtons] = {
	/* portrait          */ { 489, 22 + (kYContOffset * 0), 65, 72 },
	/* agress            */ { 559, 86 + (kYContOffset * 0), 28, 27 },
	/* jump              */ { 592, 86 + (kYContOffset * 0), 28, 27 },
	/* center            */ { 559, 56 + (kYContOffset * 0), 28, 27 },
	/* banding           */ { 592, 56 + (kYContOffset * 0), 28, 27 },
	/* namePlates        */ { 488, 94 + (kYFaceOffset * 0), 65, 15 },
	/* namePlateFrames   */ { 487, 20 + (kYFaceOffset * 0), 69, 92 }
};


static const StaticRect midBox[kNumButtons] = {
	{ 489, 22 + (kYContOffset * 1), 65, 72 },
	{ 559, 86 + (kYContOffset * 1), 28, 27 },
	{ 592, 86 + (kYContOffset * 1), 28, 27 },
	{ 559, 56 + (kYContOffset * 1), 28, 27 },
	{ 592, 56 + (kYContOffset * 1), 28, 27 },
	{ 488, 94 + (kYFaceOffset * 1), 65, 15 },
	{ 487, 20 + (kYFaceOffset * 1), 69, 92 }
};



static const StaticRect botBox[kNumButtons] = {
	{ 489, 22 + (kYContOffset * 2), 65, 72 },
	{ 559, 86 + (kYContOffset * 2), 28, 27 },
	{ 592, 86 + (kYContOffset * 2), 28, 27 },
	{ 559, 56 + (kYContOffset * 2), 28, 27 },
	{ 592, 56 + (kYContOffset * 2), 28, 27 },
	{ 488, 94 + (kYFaceOffset * 2), 65, 15 },
	{ 487, 20 + (kYFaceOffset * 2), 69, 92 }
};



// options button
GfxCompButton         *optBtn;
gEnchantmentDisplay *enchDisp;

// brother _buttons
GfxOwnerSelCompButton *julBtn;
GfxOwnerSelCompButton *phiBtn;
GfxOwnerSelCompButton *kevBtn;
GfxCompImage          *broBtnFrame;


// trio controls
GfxMultCompButton     *portBtns[kNumViews];
GfxOwnerSelCompButton *aggressBtns[kNumViews];
//GfxCompButton           *jumpBtns[kNumViews];
GfxOwnerSelCompButton *centerBtns[kNumViews];
GfxOwnerSelCompButton *bandingBtns[kNumViews];
GfxCompImage          *namePlates[kNumViews];
GfxCompImage          *namePlateFrames[kNumViews];
gArmorIndicator     *armorInd[kNumViews];

// individual
GfxMultCompButton     *indivPortBtn;
GfxOwnerSelCompButton *indivAggressBtn;
//GfxCompButton           *indivJumpBtn;
GfxOwnerSelCompButton *indivCenterBtn;
GfxOwnerSelCompButton *indivBandingBtn;
GfxCompImage          *indivNamePlate;
GfxCompImage          *indivNamePlateFrame;
gArmorIndicator     *indivArmorInd;

// mental button/indicators
GfxCompButton         *menConBtn;


// [brother panels] compressed image non-allocated pointer arrays
void **portImag[kNumViews];
void **aggressImag;
//void **jumpImag;
void **centerImag;
void **bandingImag;
void **menConBtnImag;
void **optBtnImag;
void **julBtnImag;
void **phiBtnImag;
void **kevBtnImag;

// portrait name plate things
void *namePlateImages[kNumViews];
void *namePlateFrameImag;
void *armorImag;

// brother selection button frame
void *broBtnFrameImag;

// name plate resource indexes
int16   namePlateResNum[] = { 8, 9, 10 };

// number of plate images
int16   numNamePlateRes[] = { 1, 1, 1 };

// brother resource names
ResName broNames[] = {
	{ 'J', 'U', 'L', 0 },
	{ 'P', 'H', 'I', 0 },
	{ 'K', 'E', 'V', 0 }
};

extern const uint32 containerGroupID = MKTAG('C', 'O', 'N', 'T');


// button position views
// topBox, midBox, and botBox are defined in uimetrcs.h
static const StaticRect *views[] = {
	topBox,
	midBox,
	botBox
};

// individual indicators/_buttons
static const StaticRect menConBtnRect = {485, 265, 44, 43};

// options button
static const StaticRect optBtnRect = {20, 445, 26, 15};

// brother _buttons and frame
static const StaticRect broBtnRect = {481, 450, 144, 11};
static const StaticRect julBtnRect = {482, 451, 44, 9};
static const StaticRect phiBtnRect = {531, 451, 44, 9};
static const StaticRect kevBtnRect = {580, 451, 44, 9};


StaticTextPallete genericTextPal = {9 + 15, 20, 14, 11, 23, 17};
/*  uint8   dlPen;
    uint8   urPen;
    uint8   inPen;
    uint8   dlHilitePen;
    uint8   urHilitePen;
    uint8   inHilitePen; */

//  [Added here by Talin to fix problem in Win32. I don't know if it's the right place]
class CPortrait *Portrait;

/* ===================================================================== *
   ui controls
 * ===================================================================== */

// which brother is set in the individual controls
uint16  indivBrother;

/* ===================================================================== *
   Global class declarations
 * ===================================================================== */

// these objhets have to be initialized after resource are initialized
CStatusLine             *StatusLine          = nullptr;
CMassWeightIndicator    *MassWeightIndicator = nullptr;
CHealthIndicator        *HealthIndicator     = nullptr;
CManaIndicator          *ManaIndicator       = nullptr;

// The supported DOS LIST/PRO\0 table identifies prototype 354 as mergeable Gold Coin.
uint64 getCarriedGold(GameObject *actor) {
	uint64 total = 0;
	RecursiveContainerIterator iter(actor);
	GameObject *item = nullptr;
	for (ObjectID id = iter.first(&item); id != Nothing; id = iter.next(&item)) {
		if (isObject(id) && item->proto() == g_vm->_objectProtos[354])
			total += item->getExtra();
	}
	return total;
}

bool sidebarLayoutApplied = false;

// Keep all three original click regions in a compact, nearest-neighbour icon.
class MentalButton : public GfxCompButton {
public:
	MentalButton(gPanelList &list, const Rect16 &box, void **images, uint16 brother, AppFunc *cmd)
	    : GfxCompButton(list, box, images, kNumBtnImages, brother, cmd) {}
	gPanel *hitTest(const Point16 &point) override {
		if (_id != kUiIndiv && !sidebarLayoutApplied) return nullptr;
		return GfxCompButton::hitTest(point);
	}
	void drawClipped(gPort &port, const Point16 &offset, const Rect16 &clip) override {
		if (_id != kUiIndiv && !sidebarLayoutApplied) return;
		if (!sidebarLayoutApplied) {
			GfxCompImage::drawClipped(port, offset, clip);
			return;
		}
		if (!_extent.overlap(clip)) return;
		SAVE_GPORT_STATE(port);
		byte full[44 * 43]{};
		gPixelMap source;
		source._size = Point16(44, 43);
		source._data = full;
		gPort temporary;
		temporary.setMap(&source);
		temporary.setMode(kDrawModeMatte);
		if (isGhosted()) drawCompressedImageGhosted(temporary, Point16(0, 0), getCurrentCompImage());
		else drawCompressedImage(temporary, Point16(0, 0), getCurrentCompImage());
		byte compact[28 * 27];
		for (int y = 0; y < 27; ++y)
			for (int x = 0; x < 28; ++x)
				compact[y * 28 + x] = full[(y * 43 / 27) * 44 + x * 44 / 28];
		gPixelMap image;
		image._size = Point16(28, 27);
		image._data = compact;
		port.setMode(kDrawModeMatte);
		port.bltPixels(image, 0, 0, _extent.x - offset.x, _extent.y - offset.y, 28, 27);
	}
};
GfxCompButton *trioMentalBtns[kNumViews]{};

class GoldDisplay : public gControl {
	uint64 _amount = 0;
	byte _background[45 * 43]{};
	void updateTooltip() {
		char text[48];
		Native::sprintf_s(text, "%s %llu", GOLD_HINT, static_cast<unsigned long long>(
		    getCarriedGold(GameObject::objectAddress(ActorBaseID + indivBrother))));
		g_vm->_mouseInfo->setText(text);
	}
public:
	GoldDisplay(gPanelList &list) : gControl(list, Rect16(486, 265, 45, 43), nullptr, 0, nullptr) {
		auto context = resFile->newContext(containerGroupID, "gold counter decoration");
		void *decoration = g_vm->_imageCache->requestImage(context, MKTAG('G', 'J', 'B', 0));
		byte pixels[88 * 43]{};
		gPixelMap image;
		image._size = Point16(88, 43);
		image._data = pixels;
		gPort temporary;
		temporary.setMap(&image);
		drawCompressedImage(temporary, Point16(0, 0), decoration);
		// Preserve the full circular bezel and gold corners. Original pale pixels identify
		// each interior span, including the balance symbol that needs to be removed.
		for (int y = 0; y < 43; ++y) {
			int left = 44, right = -1;
			for (int x = 0; x < 45; ++x) {
				_background[y * 45 + x] = pixels[y * 88 + x];
				if (pixels[y * 88 + x] == 34) {
					left = MIN(left, x);
					right = x;
				}
			}
			for (int x = left; x <= right; ++x)
				_background[y * 45 + x] = y < 17 ? 48 : (y < 26 ? 49 : 50);
		}
		g_vm->_imageCache->releaseImage(decoration);
		resFile->disposeContext(context);
	}
	gPanel *hitTest(const Point16 &point) override {
		return sidebarLayoutApplied && isIndivMode() ? gControl::hitTest(point) : nullptr;
	}
	void pointerMove(gPanelMessage &message) override {
		setMousePoll(!message._pointerLeave);
		if (message._pointerLeave) g_vm->_mouseInfo->setText(nullptr);
		else updateTooltip();
	}
	void refresh() {
		if (!sidebarLayoutApplied || !isIndivMode()) return;
		const uint64 amount = getCarriedGold(GameObject::objectAddress(ActorBaseID + indivBrother));
		if (_amount != amount) {
			_amount = amount;
			invalidate();
			if (g_vm->_toolBase->isMousePanel(this)) updateTooltip();
		}
	}
	void drawClipped(gPort &port, const Point16 &offset, const Rect16 &clip) override {
		if (!sidebarLayoutApplied || !_extent.overlap(clip)) return;
		SAVE_GPORT_STATE(port);
		const Rect16 box(_extent.x - offset.x, _extent.y - offset.y, _extent.width, _extent.height);
		port.setMode(kDrawModeMatte);
		gPixelMap background;
		background._size = Point16(45, 43);
		background._data = _background;
		port.bltPixels(background, 0, 0, box.x, box.y, 45, 43);
		textPallete pal(67, 48, 89, 67, 48, 89);
		char amount[32];
		Native::sprintf_s(amount, "%llu", static_cast<unsigned long long>(
		    getCarriedGold(GameObject::objectAddress(ActorBaseID + indivBrother))));
		// Render the currency prototype directly, including when no coins are carried.
		ProtoObj *coin = g_vm->_objectProtos[354];
		// The original mergeable-object artwork uses offset 3 for a pile of 25+ coins.
		Sprite *sprite = objectSprites->sprite(coin->iconSprite + 3);
		ColorTable colors;
		coin->getColorTranslation(colors);
		std::vector<byte> source(sprite->size.x * sprite->size.y, 0);
		gPixelMap icon;
		icon._size = sprite->size;
		icon._data = source.data();
		ExpandColorMappedSprite(icon, sprite, colors);
		int iconWidth = MIN<int>(25, sprite->size.x);
		int iconHeight = MAX<int>(1, sprite->size.y * iconWidth / sprite->size.x);
		if (iconHeight > 12) {
			iconHeight = 12;
			iconWidth = MAX<int>(1, sprite->size.x * iconHeight / sprite->size.y);
		}
		byte fittedIcon[25 * 12]{};
		for (int y = 0; y < iconHeight; ++y)
			for (int x = 0; x < iconWidth; ++x) {
				int sx = x * sprite->size.x / iconWidth;
				if (coin->flags & ResourceObjectPrototype::kObjPropFlipped)
					sx = sprite->size.x - 1 - sx;
				fittedIcon[y * iconWidth + x] = source[(y * sprite->size.y / iconHeight) * sprite->size.x + sx];
			}
		icon._size = Point16(iconWidth, iconHeight);
		icon._data = fittedIcon;
		port.bltPixels(icon, 0, 0, box.x + 9 + (25 - iconWidth) / 2,
		               box.y + 9 + (12 - iconHeight) / 2, iconWidth, iconHeight);
		const int width = TextWidth(&Helv11Font, amount, -1, 0) + 2;
		if (width <= 23) {
			writePlaqText(port, Rect16(box.x + 10, box.y + 20, 23, 14),
			              &Helv11Font, 0, pal, false, amount);
		} else {
			// Preserve every digit for unusually large totals without covering nearby controls.
			std::vector<byte> pixels(width * 14, 0);
			gPixelMap text;
			text._size = Point16(width, 14);
			text._data = pixels.data();
			gPort temporary;
			temporary.setMap(&text);
			writePlaqText(temporary, Rect16(1, 0, width - 2, 14), &Helv11Font, 0, pal, false, amount);
			byte fitted[23 * 14];
			for (int y = 0; y < 14; ++y)
				for (int x = 0; x < 23; ++x)
					fitted[y * 23 + x] = pixels[y * width + x * width / 23];
			text._size = Point16(23, 14);
			text._data = fitted;
			port.bltPixels(text, 0, 0, box.x + 10, box.y + 20, 23, 14);
		}
	}
};
static GoldDisplay *goldDisplay = nullptr;

/* ===================================================================== *
   Plaq writing class
 * ===================================================================== */

/* ===================================================================== *
   Plaq style text writing function
 * ===================================================================== */

void writePlaqText(gPort            &port,
                   const Rect16    &r,
                   gFont           *font,
                   int16           textPos,
                   textPallete     &pal,
                   bool            hiLite,
                   const char      *msg, ...) {
	char            lineBuf[128];
	va_list         argptr;
	Rect16          workRect;
	int16 cnt;
	gFont           *_oldFont = port._font;

	va_start(argptr, msg);
	cnt = Native::vsprintf_s(lineBuf, msg, argptr);
	va_end(argptr);
	if (cnt >= (int)sizeof(lineBuf)) {
		if (Native::language() != Native::Language::English)
			Native::reportTextOverflow("embossed text buffer", cnt, 1, sizeof(lineBuf) - 1, 1);
		cnt = strlen(lineBuf);
	}
	Native::checkTextFit(lineBuf, font, r.width, r.height, kTextStyleOutline, "embossed text");

	SAVE_GPORT_STATE(port);
	port.setMode(kDrawModeMatte);
	port.setFont(font);

	workRect = r;

	port.setColor(hiLite ? pal.dlHilitePen : pal.dlPen);
	workRect.x--;
	port.drawTextInBox(lineBuf, cnt, workRect, textPos, Point16(0,  0));

	workRect.y++;
	port.drawTextInBox(lineBuf, cnt, workRect, textPos, Point16(0, 0));

	workRect.x++;
	port.drawTextInBox(lineBuf, cnt, workRect, textPos, Point16(0, 0));

	port.setColor(hiLite ? pal.urHilitePen : pal.urPen);
	workRect.x++;
	workRect.y--;
	port.drawTextInBox(lineBuf, cnt, workRect, textPos, Point16(0,  0));

	workRect.y--;
	port.drawTextInBox(lineBuf, cnt, workRect, textPos, Point16(0,  0));

	workRect.x--;
	port.drawTextInBox(lineBuf, cnt, workRect, textPos, Point16(0,  0));


	port.setColor(hiLite ? pal.inHilitePen : pal.inPen);
	workRect.y++;
	port.drawTextInBox(lineBuf, cnt, workRect, textPos, Point16(0,  0));

	port.setFont(_oldFont);
}

void writePlaqTextPos(gPort         &port,
                      const Point16    &pos,
                      gFont            *font,
                      int16            /*textPos*/,
                      textPallete      &pal,
                      bool             hiLite,
                      const char       *msg, ...) {
	char            lineBuf[128];
	va_list         argptr;
	Point16         drawPos;
	gFont           *_oldFont = port._font;

	va_start(argptr, msg);
	Native::vsprintf_s(lineBuf, msg, argptr);
	va_end(argptr);

	SAVE_GPORT_STATE(port);
	port.setMode(kDrawModeMatte);
	port.setFont(font);

	drawPos = pos;

	port.setColor(hiLite ? pal.dlHilitePen : pal.dlPen);
	drawPos.x--;
	port.moveTo(drawPos);

	port.drawText(lineBuf, -1);

	drawPos.y++;
	port.moveTo(drawPos);

	port.drawText(lineBuf, -1);

	drawPos.x++;
	port.moveTo(drawPos);

	port.drawText(lineBuf, -1);

	port.setColor(hiLite ? pal.urHilitePen : pal.urPen);
	drawPos.x++;
	drawPos.y--;
	port.moveTo(drawPos);

	port.drawText(lineBuf, -1);

	drawPos.y--;
	port.moveTo(drawPos);

	port.drawText(lineBuf, -1);

	drawPos.x--;
	port.moveTo(drawPos);

	port.drawText(lineBuf, -1);


	port.setColor(hiLite ? pal.inHilitePen : pal.inPen);
	drawPos.y++;
	port.moveTo(drawPos);

	port.drawText(lineBuf, -1);

	port.setFont(_oldFont);
}



///////////////////////////////////////////////////////////////////
/* functions for loading and unloading sets of compressed images */


// creates an array of button images
// passed a resource context, resource ref ID and the number of images
// to sequentially load in
void **loadButtonRes(hResContext *con, int16 resID, int16 numRes) {
	int16   i, k;

	void **images = (void **)malloc(sizeof(void *)*numRes);

	for (i = 0, k = resID; i < numRes; i++, k++) {
		// get an image from the image cache
		images[i] = g_vm->_imageCache->requestImage(con, MKTAG('B', 'T', 'N', k));
	}

	return images;
}

// creates an array of images
// passed a resource context, resource ref ID, the number of images
// to sequentially load in, and the context id's
void **loadButtonRes(hResContext *con, int16 resID, int16 numRes, char a, char b, char c) {
	int16   i, k;


	void **images = (void **)malloc(sizeof(void *)*numRes);

	for (i = 0, k = resID; i < numRes; i++, k++) {
		images[i] = g_vm->_imageCache->requestImage(con, MKTAG(a, b, c, k));
	}

	return images;
}

// see LoadButtonRes
void **loadImageRes(hResContext *con, int16 resID, int16 numRes, char a, char b, char c) {
	return loadButtonRes(con, resID, numRes, a, b, c);
}

// correctly deletes any image arrays allocated with the LoadButtonRes or
// LoadImageRes sets
void unloadImageRes(void **images, int16 numRes) {
	int16   i;

	if (images) {
		for (i = 0; i < numRes; i++) {
			g_vm->_imageCache->releaseImage(images[i]);
		}

		free(images);
	}
}

// defined for setup off all button based user controls
void SetupUserControls() {
	if (g_vm->getGameId() == GID_DINO) {
		warning("TODO: SetupUserControls() for Dino");
		return;
	}

	// index variables
	uint16  n;
	uint8   index = 0;

	// resource handle
	hResContext *imageRes;

	// brother panel id's
	uint16  brotherIDs[kNumViews]   =  { kUiJulian, kUiPhillip, kUiKevin };

	// portrait resource indexes
	int16   portResNum[]    = { 0, 0, 0 };


	// image setup

	// init the resource handle with the image group context
	imageRes        = resFile->newContext(imageGroupID, "image context");


	// set up the control button images
	aggressImag      = loadButtonRes(imageRes, kAggressResNum, kNumBtnImages);

	centerImag       = loadButtonRes(imageRes, kCenterResNum, kNumBtnImages);
	bandingImag      = loadButtonRes(imageRes, kBandingResNum, kNumBtnImages);
	menConBtnImag    = loadButtonRes(imageRes, kMenConBtnResNum, kNumBtnImages);

	// setup the options button imagery
	optBtnImag       = loadButtonRes(imageRes, kOptBtnResNum, kNumBtnImages);

	// setup the brother selector button imagery and button frame
	julBtnImag       = loadButtonRes(imageRes, kJulBtnResNum, kNumBtnImages);
	phiBtnImag       = loadButtonRes(imageRes, kPhiBtnResNum, kNumBtnImages);
	kevBtnImag       = loadButtonRes(imageRes, kKevBtnResNum, kNumBtnImages);
	broBtnFrameImag  = g_vm->_imageCache->requestImage(imageRes, MKTAG('F', 'R', 'A', 'M'));


	// set up the portrait name plates
	for (n = 0; n < kNumViews; n++) {
		namePlateImages[n] = g_vm->_imageCache->requestImage(imageRes, MKTAG('B', 'T', 'N', namePlateResNum[n]));
	}

	// get the frame image
	namePlateFrameImag = g_vm->_imageCache->requestImage(imageRes, MKTAG('B', 'T', 'N', 15));
	armorImag = g_vm->_imageCache->requestImage(imageRes, MKTAG('B', 'T', 'N', 34));

	// clean out the old context
	if (imageRes) resFile->disposeContext(imageRes);
	imageRes = nullptr;

	// init the resource handle with the face group context
	imageRes = resFile->newContext(faceGroupID, "face resources");

	// set up the portrait button images
	for (n = 0; n < kNumViews; n++) {
		portImag[n]    = loadButtonRes(imageRes, portResNum[n], kNumPortImages, broNames[n].a, broNames[n].b, broNames[n].c);
	}

	// setup stand alone controls

	optBtn = new GfxCompButton(*playControls, optBtnRect, optBtnImag, kNumBtnImages, 0, cmdOptions);

	enchDisp = new gEnchantmentDisplay(*playControls, 0);

	// setup the trio user cntl _buttons
	for (n = 0; n < kNumViews; n++) {
		// portrait button
		portBtns[n]        = new GfxMultCompButton(*trioControls, views[n][index++],
		                                  portImag[n], kNumPortImages, 0, false, brotherIDs[n], cmdPortrait);

		portBtns[n]->setMousePoll(true);

		// aggressive button
		aggressBtns[n]     = new GfxOwnerSelCompButton(*trioControls, views[n][index++],
		                                  aggressImag, kNumBtnImages, brotherIDs[n], cmdAggressive);

		// name plates that go under the portraits
		armorInd[n]        = new gArmorIndicator(*trioControls, views[n][index++],
		                                  armorImag, brotherIDs[n], cmdArmor);

		// center on brother
		centerBtns[n]      = new GfxOwnerSelCompButton(*trioControls, views[n][index++],
		                                  centerImag, kNumBtnImages, brotherIDs[n], cmdCenter);

		// banding
		bandingBtns[n] = new GfxOwnerSelCompButton(*trioControls, views[n][index++],
		                              bandingImag, kNumBtnImages, brotherIDs[n], cmdBand);

		// name plates that go under the portraits
		namePlates[n] =
			createLocalizedNamePlate(*trioControls, views[n][index++], namePlateImages[n]);

		// the frames for the name plates
		namePlateFrames[n] = new GfxCompImage(*trioControls, views[n][index++],
		                                  namePlateFrameImag, 0, nullptr);

		index = 0;
	}

	// individual control _buttons

	// portrait button
	indivPortBtn = new GfxMultCompButton(*indivControls, views[0][index++],
	                          portImag[0], kNumPortImages, 0, false, kUiIndiv, cmdPortrait);
	indivPortBtn->setMousePoll(true);

	// aggressive button
	indivAggressBtn  = new GfxOwnerSelCompButton(*indivControls, views[0][index++],
	                              aggressImag, kNumBtnImages, kUiIndiv, cmdAggressive);

	indivArmorInd    = new gArmorIndicator(*indivControls, views[0][index++],
	                              armorImag, kUiIndiv, cmdArmor);
	// center on brother
	indivCenterBtn   = new GfxOwnerSelCompButton(*indivControls, views[0][index++],
	                              centerImag, kNumBtnImages, kUiIndiv, cmdCenter);

	// banding
	indivBandingBtn  = new GfxOwnerSelCompButton(*indivControls, views[0][index++],
	                              bandingImag, kNumBtnImages, kUiIndiv, cmdBand);

	// name plates that go under the portraits
	indivNamePlate =
		createLocalizedNamePlate(*indivControls, views[0][index++], namePlateImages[0]);

	// the frames for the name plates
	indivNamePlateFrame = new GfxCompImage(*indivControls, views[0][index++],
	                                 namePlateFrameImag, 0, nullptr);

	// setup the portrait object
	Portrait = new CPortrait(portBtns,      // portrait _buttons
	                                       indivPortBtn,
	                                       kNumPortImages,// num of images per button
	                                       kNumViews);   // number of brothers


	// mental container button
	menConBtn = new MentalButton(*indivControls, menConBtnRect, menConBtnImag, kUiIndiv, cmdBrain);
	for (n = 0; n < kNumViews; ++n)
		trioMentalBtns[n] = new MentalButton(*trioControls, Rect16(559, 22 + 150 * n, 28, 27),
		                                   menConBtnImag, brotherIDs[n], cmdBrain);

	goldDisplay = new GoldDisplay(*indivControls);

	// brother selection _buttons >>> need to replace these with sticky _buttons
	julBtn = new GfxOwnerSelCompButton(*indivControls, julBtnRect, julBtnImag, kNumBtnImages, kUiJulian, cmdBroChange);
	phiBtn = new GfxOwnerSelCompButton(*indivControls, phiBtnRect, phiBtnImag, kNumBtnImages, kUiPhillip, cmdBroChange);
	kevBtn = new GfxOwnerSelCompButton(*indivControls, kevBtnRect, kevBtnImag, kNumBtnImages, kUiKevin, cmdBroChange);

	// frame for brother _buttons
	broBtnFrame = new GfxCompImage(*indivControls, broBtnRect, broBtnFrameImag, kUiIndiv, nullptr);

	// make the mana indicator
	ManaIndicator = new CManaIndicator(*indivControls);
	ManaIndicator->setMousePoll(true);

	// get rid of the resource contexts
	if (imageRes) {
		resFile->disposeContext(imageRes);
		imageRes = nullptr;
	}

	//The controls need to be enabled but undrawn at startup
	//if ( displayEnabled() )
	//  g_vm->_userControlsSetup = true;
	layoutUserControls(Native::displayLayout().sidebarOffset);
	updateAllUserControls();
}

void layoutUserControls(int16 sidebarDelta) {
	trioControls->translateControls(sidebarDelta);
	indivControls->translateControls(sidebarDelta);
	const bool alternate = ConfMan.getBool("alternate_sidebar");
	const int x = Native::displayLayout().sidebarOffset;
	menConBtn->setControlExtent(alternate ? Rect16(559 + x, 22, 28, 27)
	                                       : Rect16(menConBtnRect.x + x, menConBtnRect.y, 44, 43));
	for (int i = 0; i < kNumViews; ++i) {
		trioMentalBtns[i]->setControlExtent(Rect16(559 + x, 22 + 150 * i, 28, 27));
		trioMentalBtns[i]->enable(alternate);
		centerBtns[i]->setControlExtent(Rect16(559 + x, (alternate ? 54 : 56) + 150 * i, 28, 27));
		bandingBtns[i]->setControlExtent(Rect16(592 + x, (alternate ? 54 : 56) + 150 * i, 28, 27));
	}
	indivCenterBtn->setControlExtent(Rect16(559 + x, alternate ? 54 : 56, 28, 27));
	indivBandingBtn->setControlExtent(Rect16(592 + x, alternate ? 54 : 56, 28, 27));
	HealthIndicator->layout(alternate);
	if (indivCviewTop) {
		auto r = indivCviewTop->getExtent();
		r.x = indivReadyContInfoTop.xPos + x;
		r.y = indivReadyContInfoTop.yPos + 8;
		indivCviewTop->setControlExtent(r);
	}
	for (int i = 0; i < kNumViews; ++i) {
		if (!TrioCviews[i]) continue;
		auto r = TrioCviews[i]->getExtent();
		r.x = trioReadyContInfo[i].xPos + x;
		TrioCviews[i]->setControlExtent(r);
	}
	if (indivCviewBot) {
		auto r = indivCviewBot->getExtent();
		r.x = indivReadyContInfoBot.xPos + x;
		indivCviewBot->setControlExtent(r);
	}
	sidebarLayoutApplied = alternate;
	if (StatusLine)
		StatusLine->setControlExtent(Rect16(49, 445, 391 + Native::displayLayout().sidebarOffset, 15));
	if (AboutButton)
		AboutButton->setControlExtent(Rect16(443 + x, 445, 14, 15));
	if (enchDisp)
		enchDisp->setControlExtent(Rect16(0, 0, Native::displayLayout().screenWidth - 10, 18));
}

bool applySidebarLayout() {
	if (sidebarLayoutApplied == ConfMan.getBool("alternate_sidebar")) return false;
	layoutUserControls(0);
	g_vm->_toolBase->leavePanel();
	reDrawScreen();
	g_platform->updateScreen();
	return true;
}

void enableUserControls() {
	g_vm->_userControlsSetup = true;
}

void disableUserControls() {
	g_vm->_userControlsSetup = false;
}

// defines the cleanup for ALL user interface controls
void CleanupUserControls() {
	goldDisplay = nullptr;
	for (auto &button : trioMentalBtns) button = nullptr;
	g_vm->_userControlsSetup = false;
	CleanupButtonImages();
}

// defines the cleaup for the global button image array
void CleanupButtonImages() {
	int16 i;

	// deallocates the images in the array and the arrays themselves
	unloadImageRes(aggressImag, kNumBtnImages);
//	unloadImageRes( jumpImag   , kNumBtnImages );
	unloadImageRes(centerImag, kNumBtnImages);
	unloadImageRes(bandingImag, kNumBtnImages);
	unloadImageRes(menConBtnImag, kNumBtnImages);


	// dealloc the imag for the option button
	unloadImageRes(optBtnImag, kNumBtnImages);

	// dealloc brother's indiv mode _buttons
	unloadImageRes(julBtnImag, kNumBtnImages);
	unloadImageRes(phiBtnImag, kNumBtnImages);
	unloadImageRes(kevBtnImag, kNumBtnImages);


	// portraits
	for (i = 0; i < kNumViews; i++) {
		unloadImageRes(portImag[i], kNumPortImages);
	}

	// name plate frame
	g_vm->_imageCache->releaseImage(namePlateFrameImag);
	g_vm->_imageCache->releaseImage(armorImag);

	// release name frames
	g_vm->_imageCache->releaseImage(broBtnFrameImag);

	// name plates
	for (i = 0; i < kNumViews; i++) {
		g_vm->_imageCache->releaseImage(namePlateImages[i]);
	}
}

void updateIndicators() {
	if (goldDisplay) goldDisplay->refresh();
	HealthIndicator->update();
	MassWeightIndicator->update();

	// mana indicator update check
	if (isIndivMode()) {
		if (ManaIndicator->needUpdate(g_vm->_playerList[getCenterActorPlayerID()])) {
			// redraw the region that is not covered by any other window
			ManaIndicator->invalidate();
		}
	}
}


//>>>
/* ===================================================================== *
   These should become methods of the playerActor class
 * ===================================================================== */

template< class T >
inline T GetRatio(T curUnits, T maxUnits, T ratio) {
	uint16 delt;

	if (maxUnits < ratio) {
		delt = ratio / maxUnits;

		curUnits *= delt;
	} else {
		delt = maxUnits / ratio;

		curUnits /= delt;
	}

	return clamp(0, curUnits, ratio);
}

uint16 getWeightRatio(GameObject *obj, uint16 &maxRatio, bool bReturnMaxRatio) {
	assert(isObject(obj) || isActor(obj));

	uint16 weight;
	uint16 maxWeight;

	// get the mass capacity for this container
	maxWeight = obj->massCapacity();

	// get the total mass this container is holding
	weight = obj->totalContainedMass();


	if (bReturnMaxRatio) {
		maxRatio = maxWeight;
		return weight;
	} else {
		return  maxWeight != unlimitedCapacity
		        ?   GetRatio(weight, maxWeight, maxRatio)
		        :   0;
	}
}

uint16 getBulkRatio(GameObject *obj, uint16 &maxRatio, bool bReturnMaxRatio) {
	assert(isObject(obj) || isActor(obj));

	uint16 maxBulk;
	uint16 bulk;

	//  get the bulk capacity for this container
	maxBulk = obj->bulkCapacity();

	// get the total bulk this container is holding
	bulk = obj->totalContainedBulk();

	if (bReturnMaxRatio) {
		maxRatio = maxBulk;
		return bulk;
	} else {
		return  maxBulk != unlimitedCapacity
		        ?   GetRatio(bulk, maxBulk, maxRatio)
		        :   0;
	}
}

/* ===================================================================== *
   Application functions
 * ===================================================================== */

void updateReadyContainers() {
	// if in individual mode
	if (g_vm->_indivControlsFlag) {
		indivCviewTop->invalidate();
		indivCviewBot->invalidate();
	} else if (TrioCviews[getCenterActorPlayerID()]) {
		TrioCviews[getCenterActorPlayerID()]->invalidate();
	}
}

void setEnchantmentDisplay() {
	if (enchDisp) enchDisp->setValue(getCenterActorPlayerID());
}

// sets the individual brother control state _buttons
void setIndivBtns(uint16 brotherID) {    // top = 0, mid = 1, bot = 2
	g_vm->_indivControlsFlag = true;

	// set the indiv bro
	indivBrother = brotherID;

	// set all the individual brother _buttons to the correct states
	indivCenterBtn->select(centerBtns[brotherID]->isSelected());
	indivCenterBtn->ghost(centerBtns[brotherID]->isGhosted());
	//_indivStarBtn->setCurrent( ( uint16 )_starBtns[brotherID]->getCurrent() );
	indivPortBtn->setImages(portImag[brotherID]);
	indivNamePlate->setImage(namePlateImages[brotherID]);
	Portrait->set(kUiIndiv, Portrait->getCurrentState(brotherID));
	indivBandingBtn->select(bandingBtns[brotherID]->isSelected());
	indivBandingBtn->ghost(bandingBtns[brotherID]->isGhosted());
	indivAggressBtn->select(aggressBtns[brotherID]->isSelected());
	indivAggressBtn->ghost(aggressBtns[brotherID]->isGhosted());
	indivArmorInd->setValue(brotherID);
	indivArmorInd->ghost(armorInd[brotherID]->isGhosted());
	setEnchantmentDisplay();

	// point the read containers to the correct brother
	if (brotherID >= kPlayerActors)
		brotherID = kPlayerActors - 1;

	indivCviewTop->setContainer(GameObject::objectAddress(ActorBaseID + brotherID));
	indivCviewTop->ghost(TrioCviews[brotherID]->isGhosted());
	indivCviewBot->setContainer(GameObject::objectAddress(ActorBaseID + brotherID));
	indivCviewBot->ghost(TrioCviews[brotherID]->isGhosted());

	// now set the indicators for mass and bulk
	uint16 pieWeightRatio   = MassWeightIndicator->getMassPieDiv();
	uint16 _pieBulkRatio     = MassWeightIndicator->getBulkPieDiv();
	PlayerActor *brother    = g_vm->_playerList[brotherID];

	MassWeightIndicator->setMassPie(getWeightRatio(brother->getActor(), pieWeightRatio, false));
	MassWeightIndicator->setBulkPie(getBulkRatio(brother->getActor(), _pieBulkRatio, false));
}

// sets the trio brothers control state _buttons
void setTrioBtns() {
	g_vm->_indivControlsFlag = false;

	// reset any value that might have changed in idividual mode
	centerBtns[indivBrother]->select(indivCenterBtn->isSelected());
	bandingBtns[indivBrother]->select(indivBandingBtn->isSelected());
	Portrait->set(indivBrother, Portrait->getCurrentState(kUiIndiv));
	aggressBtns[indivBrother]->select(indivAggressBtn->isSelected());

	armorInd[indivBrother]->setValue(indivBrother);
	setEnchantmentDisplay();
}

void setControlPanelsToIndividualMode(uint16 brotherID) {
	// copy the button/indicator states to the indiv _buttons
	setIndivBtns(brotherID);

	// set the mode controls
	trioControls->show(false, false);
	indivControls->show(true, true);
	trioControls->show(false, true);
}

void setControlPanelsToTrioMode() {
	setTrioBtns();
	indivControls->show(false, false);
	trioControls->show(true, true);
	indivControls->show(false, true);
}

void toggleIndivMode() {
	if (g_vm->_indivControlsFlag) setControlPanelsToTrioMode();
	else setControlPanelsToIndividualMode(getCenterActorPlayerID());
}

void setCenterBrother(uint16 whichBrother) {
	//  If we picked up anything, then put it back.
	g_vm->_mouseInfo->replaceObject();

	// set the new center actor
	setCenterActor(g_vm->_playerList[whichBrother]);
}

uint16 translatePanID(uint16 panID) {
	// individual mode brother id translation
	if (panID == kUiIndiv) {
		panID = indivBrother;
	}

	return panID;
}

void updateBrotherPortrait(uint16 brotherID, int16 pType) {
	if (g_vm->_userControlsSetup) {
		Portrait->set(brotherID, (PortraitType)pType);

		if (brotherID == indivBrother)
			Portrait->set(kUiIndiv, (PortraitType)pType);
	}
}

void updateBrotherAggressionButton(uint16 brotherID, bool aggressive) {
	if (g_vm->_userControlsSetup) {
		aggressBtns[brotherID]->select(aggressive);
		aggressBtns[brotherID]->ghost(isBrotherDead(brotherID));

		if (brotherID == indivBrother) {
			indivAggressBtn->select(aggressive);
			indivAggressBtn->ghost(isBrotherDead(brotherID));
		}

		//  possibly change portrait type
		recalcPortraitType(brotherID);
	}
}

void updateBrotherBandingButton(uint16 brotherID, bool banded) {
	if (g_vm->_userControlsSetup) {
		bandingBtns[brotherID]->select(banded);
		bandingBtns[brotherID]->ghost(isBrotherDead(brotherID));

		if (brotherID == indivBrother) {
			indivBandingBtn->select(banded);
			indivBandingBtn->ghost(isBrotherDead(brotherID));
		}
	}
}

void updateBrotherRadioButtons(uint16 brotherID) {
	if (g_vm->_userControlsSetup) {
		bool    jul = (kUiJulian == brotherID);
		bool    phi = (kUiPhillip == brotherID);
		bool    kev = (kUiKevin == brotherID);

		// set the selection _buttons to the correct states
		julBtn->select(jul);
		phiBtn->select(phi);
		kevBtn->select(kev);

		julBtn->ghost(isBrotherDead(kUiJulian));
		phiBtn->ghost(isBrotherDead(kUiPhillip));
		kevBtn->ghost(isBrotherDead(kUiKevin));

		// set the center brother _buttons
		centerBtns[kUiJulian]->select(jul);
		centerBtns[kUiPhillip]->select(phi);
		centerBtns[kUiKevin]->select(kev);

		centerBtns[kUiJulian]->ghost(isBrotherDead(kUiJulian));
		centerBtns[kUiPhillip]->ghost(isBrotherDead(kUiPhillip));
		centerBtns[kUiKevin]->ghost(isBrotherDead(kUiKevin));

		if (brotherID == indivBrother) {
			indivCenterBtn->select(true);
			indivCenterBtn->ghost(isBrotherDead(brotherID));
		}

		if (g_vm->_indivControlsFlag)
			setControlPanelsToIndividualMode(brotherID);
	}
}

void updateBrotherArmor(uint16 brotherID) {
	if (g_vm->_userControlsSetup) {
		armorInd[brotherID]->setValue(brotherID);
		armorInd[brotherID]->ghost(isBrotherDead(brotherID));

		if (brotherID == indivBrother) {
			indivArmorInd->setValue(brotherID);
			indivArmorInd->ghost(isBrotherDead(brotherID));
		}
	}
}

static void refreshBrotherControls(PlayerActorID brotherID) {
	bool dead = isBrotherDead(brotherID);

	updateBrotherBandingButton(brotherID, isBanded(brotherID));
	updateBrotherAggressionButton(brotherID, isAggressive(brotherID));
	updateBrotherPortrait(brotherID, getPortraitType(brotherID));
	updateBrotherArmor(brotherID);

	// if in individual mode, ghost containers if he's dead
	if (brotherID == indivBrother) {
		indivCviewTop->ghost(dead);
		indivCviewBot->ghost(dead);
	}

	//  Ghost the ready container if he's dead.
	TrioCviews[brotherID]->ghost(dead);
}

void updateAllUserControls() {
	if (!displayEnabled()) {
		reDrawScreen();
		return;
	}
	if (!g_vm->_userControlsSetup || g_vm->getGameId() != GID_FTA2)
		return;
	const uint16 centerBrotherID = getCenterActorPlayerID();
	if (g_vm->_indivControlsFlag)
		setControlPanelsToIndividualMode(indivBrother);
	else
		setControlPanelsToTrioMode();
	updateBrotherRadioButtons(centerBrotherID);
	for (uint16 brotherID = 0; brotherID < kNumViews; ++brotherID)
		refreshBrotherControls(brotherID);
}

void updateBrotherControls(PlayerActorID brotherID) {
	if (g_vm->_userControlsSetup) {
		updateBrotherRadioButtons(getCenterActorPlayerID());
		refreshBrotherControls(brotherID);
	}
}

// button call backs
bool isIndivMode() {
	return g_vm->_indivControlsFlag;
}

void initUIState() {
	g_vm->_indivControlsFlag = false;
	indivBrother = 0;

	//updateAllUserControls();
}

void saveUIState(Native::OutSaveFile *outS) {
	debugC(2, kDebugSaveload, "Saving UIState");

	outS->write("UIST", 4);

	CHUNK_BEGIN;
	out->writeUint16LE(g_vm->_indivControlsFlag);
	out->writeUint16LE(indivBrother);
	CHUNK_END;

	debugC(3, kDebugSaveload, "..._indivControlsFlag = %d", g_vm->_indivControlsFlag);
	debugC(3, kDebugSaveload, "... indivBrother = %d", indivBrother);
}

void loadUIState(Native::InSaveFile *in) {
	debugC(2, kDebugSaveload, "Loading UIState");

	g_vm->_indivControlsFlag = in->readUint16LE();
	indivBrother = in->readUint16LE();

	debugC(3, kDebugSaveload, "... _indivControlsFlag = %d", g_vm->_indivControlsFlag);
	debugC(3, kDebugSaveload, "... indivBrother = %d", indivBrother);

	updateAllUserControls();
}

void cleanupUIState() {
	if (StatusLine != nullptr)
		StatusLine->clear();
}

bool isBrotherDead(PlayerActorID brotherID) {
	return (getPlayerActorAddress(brotherID)->getActor()->isDead());
}

void StatusMsg(const Native::LocalizedMessage &message) {
	if (StatusLine) StatusLine->setLocalizedLine(message, 500);
}

void StatusMsg(const char *format, std::initializer_list<Native::LocalizedMessage> arguments) {
	auto message = Native::LocalizedMessage::ui(format);
	message.arguments = arguments;
	message.formatted = true;
	StatusMsg(message);
}

} // end of namespace Saga2
