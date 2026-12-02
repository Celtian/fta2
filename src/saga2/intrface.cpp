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
#include "saga2/intrface.h"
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

class gArmorIndicator : public GfxCompImage {
public:
	ArmorAttributes  _attr;
	void drawClipped(gPort &,
	                 const   Point16 &,
	                 const   Rect16 &) override;

	void setValue(PlayerActorID pID);

	gArmorIndicator(gPanelList &list, const Rect16 &box, void *img, uint16 ident, AppFunc *cmd = nullptr)
		: GfxCompImage(list, box, img, ident, cmd) {
		_attr.damageAbsorbtion = 0;
		_attr.damageDivider = 1;
		_attr.defenseBonus = 0;
	}
};

//	Private subclass of gControl for enchantment display
//	REM: Some of this should probably be moved to a header file, even though no-one
//	is ever going to need it other than this file.

enum enchantmentIcons {
	iconInvisible = 0,
	iconDetectPoison,
	iconSoulSight,
	iconPoisoned,
	iconParalysed,
	iconClumsy,
	iconFrozen,
	iconConstrained,
	iconAfraid,
	iconSeawalk,
	iconHaste,
	iconFirewalk,
	iconSurestrike,
	iconAdrenalFervor,
	iconInnerBalance,
	iconShadowWalk,
	iconBattleFever,
	iconSunWard,
	iconNetherWard,
	iconSpellBarrier,
	iconIronskin,
	iconNumbscent,
	iconProtectEvil,
	iconProtectUndead,
	iconProtectGhosts,
	iconCushionAir,
	iconResistImpact,
	iconResistSlash,
	iconResistProjectile,
	iconResistFire,
	iconResistAcid,
	iconResistHeat,
	iconResistCold,
	iconResistLightning,
	iconResistPoison,
	iconResistPsionic,
	iconResistDirectMagic,
	iconImmuneFire,
	iconImmuneAcid,
	iconImmuneHeat,
	iconImmuneCold,
	iconImmuneLightning,
	iconImmunePoison,
	iconImmunePsionic,

	iconCount
};

const char *enchantmentNames[] = {
	"Invisible",
	"Detect Poison",
	"Soul Sight",
	"Poisoned",
	"Paralysed",
	"Clumsy",
	"Frozen",
	"Constrained",
	"Afraid",
	"Seawalk",
	"Haste",
	"Fire Walk",
	"Surestrike",
	"Adrenal Fervor",
	"Inner Balance",
	"Shadow Walk",
	"Battle Fever",
	"Sun Ward",
	"Nether Ward",
	"Spell Barrier",
	"Ironskin",
	"Numbscent",
	"Protection from Evil",
	"Protection from Undead",
	"Protection from Ghosts",
	"Cushion of Air",
	"Resist impact damage",
	"Resist slashing damage",
	"Resist projectile damage",
	"Resist Fire / Yellow Magic",
	"Resist Acid / Violet Magic",
	"Resist Heat / Red Magic",
	"Resist Cold / Blue Magic",
	"Resist Lightning / Orange Magic",
	"Resist Poison / Green Magic",
	"Resist Mental Damage",
	"Resist Direct Magic",
	"Immunity to Fire / Yellow Magic",
	"Immunity to Acid / Violet Magic",
	"Immunity to Heat / Red Magic",
	"Immunity to Cold / Blue Magic",
	"Immunity to Lightning / Orange Magic",
	"Immunity to Poison / Green Magic",
	"Immunity to Mental Damage",

	nullptr
};

class gEnchantmentDisplay : public gControl {

	uint8       _iconFlags[iconCount];

	void drawClipped(gPort &, const Point16 &, const Rect16 &) override;
	void pointerMove(gPanelMessage &msg) override;
public:
	void setValue(PlayerActorID pID);

	gEnchantmentDisplay(gPanelList &list, uint16 ident, AppFunc *cmd = nullptr)
		: gControl(list, Rect16(0, 0, 630, 18), nullptr, ident, cmd) {
		memset(_iconFlags, 0, sizeof(_iconFlags));
	}
};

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

// The original portrait names are part of the compressed artwork.
class LocalizedNamePlate : public GfxCompImage {
	struct Letter { bool fromPhillip; int x, width; bool acute = false, isF = false; };
	struct LetterPosition { int destination, layer; byte color; };
	static void paintLetter(std::vector<byte> &pixels, const std::vector<byte> &source,
	                        const Letter &letter, LetterPosition position) {
		const auto [destination, layer, color] = position;
	for (int y = 2; y < 13; ++y) {
		for (int x = 0; x < letter.width; ++x) {
			bool ink = source[y * 65 + letter.x + x] == 10;
			// P supplies F's stem and crossbars; remove its bowl sides.
			if (letter.isF && (y == 5 || y == 6) && x >= 2) ink = false;
			if (letter.acute && ((y == 2 && x >= 4) || (y == 3 && x >= 3 && x <= 4))) ink = true;
			const int dx = destination + x - layer, dy = y + layer;
			if (ink && dx >= 2 && dx < 64 && dy < 15) pixels[dy * 65 + dx] = color;
		}
	}
	}
	void drawClipped(gPort &port, const Point16 &offset, const Rect16 &clip) override {
		void *image = getCurrentCompImage();
		if (Native::language() != Native::Language::Czech || image == namePlateImages[2]) {
			GfxCompImage::drawClipped(port, offset, clip);
			return;
		}
		if (!image || !_extent.overlap(clip)) return;
		gPixelMap stamp;
		stamp._size = Point16(65, 15);
		std::vector<byte> pixels(stamp.bytes(), 0);
		stamp._data = pixels.data();
		gPort temporary;
		temporary.setMap(&stamp);
		drawCompressedImage(temporary, Point16(0, 0), image);
		// Keep the engraved lettering from the user's artwork, including its bold
		// strokes. A UI font does not match these names. No extracted art is stored.
		std::vector<byte> julian(stamp.bytes(), 0), phillip(stamp.bytes(), 0);
		stamp._data = julian.data();
		temporary.setMap(&stamp);
		drawCompressedImage(temporary, Point16(0, 0), namePlateImages[0]);
		stamp._data = phillip.data();
		temporary.setMap(&stamp);
		drawCompressedImage(temporary, Point16(0, 0), namePlateImages[1]);
		stamp._data = pixels.data();
		// Tile clear, textured pixels over the complete old text and its shadow.
		// The last three rows also contain English lettering, not a bottom border.
		const auto original = pixels;
		for (int y = 3; y < 15; ++y)
			for (int x = 10; x < 56; ++x)
				pixels[y * 65 + x] = original[y * 65 + 56 + (x - 10) % 9];

		const Letter julianLetters[] = {
			{false, 15, 6}, {false, 22, 6}, {false, 29, 3},
			{false, 34, 2}, {false, 38, 6, true}, {false, 46, 6}
		};
		const Letter filipLetters[] = {
			{true, 14, 6, false, true}, {true, 30, 2}, {true, 34, 3},
			{true, 44, 2}, {true, 48, 6}
		};
		const bool first = image == namePlateImages[0];
		const Letter *letters = first ? julianLetters : filipLetters;
		const int count = first ? ARRAYSIZE(julianLetters) : ARRAYSIZE(filipLetters);
		int width = -2;
		for (int i = 0; i < count; ++i) width += letters[i].width + 2;
		// Paint the three original shadow tones before the white foreground.
		for (int layer = 3; layer >= 0; --layer) {
			int destination = (65 - width) / 2;
			const byte color = layer == 3 ? 17 : layer == 2 ? 19 : layer == 1 ? 24 : 10;
			for (int i = 0; i < count; ++i) {
				const auto &letter = letters[i];
				const auto &source = letter.fromPhillip ? phillip : julian;
				paintLetter(pixels, source, letter, {destination, layer, color});
				destination += letter.width + 2;
			}
		}
		port.bltPixels(stamp, 0, 0, _extent.x - offset.x, _extent.y - offset.y, 65, 15);
	}
public:
	using GfxCompImage::GfxCompImage;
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
		namePlates[n]  = new LocalizedNamePlate(*trioControls, views[n][index++],
		                              namePlateImages[n], 0, nullptr);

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
	indivNamePlate  = new LocalizedNamePlate(*indivControls, views[0][index++],
	                             namePlateImages[0], 0, nullptr);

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

uint16 getWeightRatio(GameObject *obj, uint16 &maxRatio, bool bReturnMaxRatio = true) {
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


uint16 getBulkRatio(GameObject *obj, uint16 &maxRatio, bool bReturnMaxRatio = true) {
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

void updateAllUserControls() {
	if (displayEnabled()) {
		if (g_vm->_userControlsSetup && g_vm->getGameId() == GID_FTA2) {
			uint16      centerBrotherID = getCenterActorPlayerID(),
			            brotherID;

			if (g_vm->_indivControlsFlag)
				setControlPanelsToIndividualMode(indivBrother);
			else
				setControlPanelsToTrioMode();

			updateBrotherRadioButtons(centerBrotherID);
			for (brotherID = 0; brotherID < kNumViews; brotherID++) {
				bool    dead = isBrotherDead(brotherID);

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
		}
	} else {
		reDrawScreen();
	}
}

void updateBrotherControls(PlayerActorID brotherID) {
	if (g_vm->_userControlsSetup) {
		bool    dead = isBrotherDead(brotherID);

		updateBrotherRadioButtons(getCenterActorPlayerID());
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
}

// button call backs
static void dropOnPortrait(GameObject *mouseObject, uint16 panID) {
	PlayerActor     *pa = getPlayerActorAddress(translatePanID(panID));
	Actor           *centerActorPtr = getCenterActor();

	//  we dropped the object onto another object
	if (g_vm->_mouseInfo->getDoable()) {
		int16   intent = g_vm->_mouseInfo->getIntent();

		g_vm->_mouseInfo->replaceObject();
		if (intent == GrabInfo::kIntUse) {
			//  If we are using an intangible object (spell) then consider
			//  the owner of the spell to be the center actor for the rest
			//  of this action.
			if (mouseObject->proto()->containmentSet() & ProtoObj::kIsIntangible) {
				ObjectID    possessor = mouseObject->possessor();

				if (possessor != Nothing) {
					centerActorPtr = (Actor *)GameObject::objectAddress(possessor);
				}
			}

			MotionTask::useObjectOnObject(
			    *centerActorPtr,
			    *mouseObject,
			    *pa->getActor());
		} else if (intent == GrabInfo::kIntDrop) {
			MotionTask::dropObjectOnObject(
			    *centerActorPtr,
			    *mouseObject,
			    *pa->getActor(),
			    g_vm->_mouseInfo->getMoveCount());
		}

//				( ( gGenericControl * )ev.panel )->disableDblClick();
		//  clickActionDone = true;
	} else if (g_vm->_mouseInfo->getIntent() == GrabInfo::kIntUse) {
		g_vm->_mouseInfo->replaceObject();
//				clickActionDone = true;
	}
}

APPFUNC(cmdPortrait) {
	const int bufSize = 80;
	const int stateBufSize = 60;

	uint16  panID = ev.panel->_id;
	GameObject      *mouseObject = g_vm->_mouseInfo->getObject();   // object being dragged

	switch (ev.eventType) {

	case kEventNewValue:

		if (mouseObject != nullptr) {
			dropOnPortrait(mouseObject, panID);
		} else if (panID != kUiIndiv) {
			if (!isBrotherDead(panID)) {
				setCenterBrother(panID);
				setControlPanelsToIndividualMode(panID);
			}
		} else if (panID == kUiIndiv) {
			setControlPanelsToTrioMode();
		}
		break;

	case kEventMouseMove:

		if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
			g_vm->_mouseInfo->setDoable(true);
			break;
		}

//		if (ev.value == gCompImage::enter)
		{
			if (mouseObject != nullptr) {
				PlayerActor     *pa = getPlayerActorAddress(translatePanID(panID));
				Actor           *targetActor = pa->getActor(),
				                 *enactor = getCenterActor();

				g_vm->_mouseInfo->setText(nullptr);

				if ((enactor->getLocation() - targetActor->getLocation()).quickHDistance() > 96) {
					g_vm->_mouseInfo->setDoable(false);
				} else {
					g_vm->_mouseInfo->setDoable(true);
				}
			} else {

				// working buffer
				char buf[bufSize];
				char state[stateBufSize];
				uint16 brotherID = translatePanID(panID);

				Portrait->getStateString(state, stateBufSize, brotherID);

				switch (brotherID) {
				case kUiJulian:
					Native::sprintf_s(buf, "%s %s", JULIAN_BROSTATE, state);
					break;
				case kUiPhillip:
					Native::sprintf_s(buf, "%s %s", PHILLIP_BROSTATE, state);
					break;
				case kUiKevin:
					Native::sprintf_s(buf, "%s %s", KEVIN_BROSTATE, state);
					break;
				}
				// set the text in the cursor
				g_vm->_mouseInfo->setText(buf);
			}
		}
		break;

	default:
		break;
	}
}

void toggleAgression(PlayerActorID bro, bool all) {
	int16   wasAggressive = isAggressive(bro);

	if (all) {
		for (int i = 0; i < kPlayerActors; i++)
			setAggression(i, !wasAggressive);
	} else setAggression(bro, !wasAggressive);
}

APPFUNC(cmdAggressive) {
	uint16 transBroID = translatePanID(ev.panel->_id);

	// check for message update stuff
	// and aggression update
	if (ev.eventType == kEventNewValue) {
		toggleAgression(transBroID, rightButtonState());
//		int16   wasAggressive = isAggressive( transBroID );

//		if (rightButtonState())
//		{
//			for (int i = 0; i < kPlayerActors; i++)
//				setAggression( i, !wasAggressive );
//		}
//		else setAggression( transBroID, !wasAggressive );
	} else if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kEnter) {
			// set the text in the cursor
			g_vm->_mouseInfo->setText(isAggressive(transBroID)
			                  ? ON_AGRESS
			                  : OFF_AGRESS);
		} else if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
		}
	}
}

/*
APPFUNC( cmdJump )
{
    if( ev.eventType == kEventNewValue )
    {
        jump = !jump;

        if( jump )
        {
            setMouseImage( CloseBx1Image, 0, 0 );
        }
        else
        {
            setMouseImage( ArrowImage, 0, 0 );
        }
    }
}
*/

APPFUNC(cmdArmor) {
	if (ev.eventType == kEventMouseMove) {

		if (ev.value == GfxCompImage::kEnter) {
			gArmorIndicator *gai = (gArmorIndicator *)ev.panel;
			char    buf[128];

			if (gai->_attr.damageAbsorbtion == 0
			        &&  gai->_attr.defenseBonus == 0) {
				g_vm->_mouseInfo->setText(NO_ARMOR);
			} else {
				Native::sprintf_s(buf,
				        DESC_ARMOR,
				        gai->_attr.damageAbsorbtion,
				        gai->_attr.damageDivider,
				        gai->_attr.defenseBonus);

				// set the text in the cursor
				g_vm->_mouseInfo->setText(buf);
			}
		} else if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
		}
	}
}

APPFUNC(cmdCenter) {
	uint16 transBroID = translatePanID(ev.panel->_id);

	if (ev.eventType == kEventNewValue) {
		if (rightButtonState())
			setCenterBrother((transBroID + 1) % kPlayerActors);
		else setCenterBrother(transBroID);
	}
	if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kEnter) {
			// set the text in the cursor
			g_vm->_mouseInfo->setText(getCenterActorPlayerID() == transBroID
			                  ? ON_CENTER
			                  : OFF_CENTER);
		} else if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
		}
	}
}

void toggleBanding(PlayerActorID bro, bool all) {
	int16   wasBanded = isBanded(bro);

	if (all) {
		for (int i = 0; i < kPlayerActors; i++)
			setBanded(i, !wasBanded);
	} else setBanded(bro, !wasBanded);
}

APPFUNC(cmdBand) {
	uint16 transBroID = translatePanID(ev.panel->_id);

	if (ev.eventType == kEventNewValue) {
		toggleBanding(transBroID, rightButtonState());
//		int16   wasBanded = isBanded( transBroID );
//
//		if (rightButtonState())
//		{
//			for (int i = 0; i < kPlayerActors; i++)
//				setBanded( i, !wasBanded );
//		}
//		else setBanded( transBroID, !wasBanded );
	} else if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kEnter) {
			// set the text in the cursor
			g_vm->_mouseInfo->setText(isBanded(transBroID)
			                  ? ON_BANDED
			                  : OFF_BANDED);
		} else if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
		}
	}
}

APPFUNC(cmdOptions) {
	if (ev.eventType == kEventNewValue) {
		OptionsDialog();
		//openOptionsPanel();
	} else if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kEnter)        g_vm->_mouseInfo->setText(OPTIONS_PANEL);
		else if (ev.value == GfxCompImage::kLeave) g_vm->_mouseInfo->setText(nullptr);
	}
}

APPFUNC(cmdBroChange) {
	if (ev.eventType == kEventNewValue) {
		if (!isBrotherDead(ev.panel->_id)) {
			setCenterBrother(ev.panel->_id);
			// this sets up the _buttons in trio mode to the correct
			// state ( must be called before indiv mode switchtes )
			setTrioBtns();
			setControlPanelsToIndividualMode(ev.panel->_id);
		}
	} else if (ev.eventType == kEventMouseMove) {
		const int bufSize = 80;
		const int stateBufSize = 60;

		uint16  panID = ev.panel->_id;

		if (ev.value == GfxCompImage::kEnter) {
			// working buffer
			char buf[bufSize];
			char state[stateBufSize];
			uint16 brotherID = translatePanID(panID);

			Portrait->getStateString(state, stateBufSize, brotherID);

			switch (brotherID) {
			case kUiJulian:
				Native::sprintf_s(buf, "%s %s", JULIAN_BROSTATE, state);
				break;
			case kUiPhillip:
				Native::sprintf_s(buf, "%s %s", PHILLIP_BROSTATE, state);
				break;
			case kUiKevin:
				Native::sprintf_s(buf, "%s %s", KEVIN_BROSTATE, state);
				break;
			}
			// set the text in the cursor
			g_vm->_mouseInfo->setText(buf);
		} else if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
		}
	}
}

APPFUNC(cmdHealthStar) {
	uint16 transBroID = translatePanID(ev.panel->_id);

	if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
			return;
		}

		if (ev.value == GfxCompImage::kEnter) {
			ev.panel->setMousePoll(true);
		}

		// get the stats for the selected brother
		int16 baseVitality = g_vm->_playerList[transBroID]->getBaseStats().vitality;
		int16 currVitality = g_vm->_playerList[transBroID]->getEffStats()->vitality;

		char buf[40];

		Native::sprintf_s(buf, "%s %d/%d", HEALTH_HINT, currVitality, baseVitality);
		g_vm->_mouseInfo->setText(buf);
	}
}

APPFUNC(cmdMassInd) {
	gWindow         *win = nullptr;
	GameObject      *_containerObject = nullptr;

	if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kEnter) {
			const   int bufSize     = 40;
			int     curWeight;
			uint16  baseWeight;
			char    buf[bufSize];

			win = ev.panel->getWindow();        // get the window pointer

			assert(win);

			// is it something other than the brother's indicators?
			if (ev.panel->_id > 1) {
				_containerObject = (GameObject *)win->_userData;
			} else {
				_containerObject = (GameObject *)g_vm->_playerList[getCenterActorPlayerID()]->getActor();
			}

			assert(_containerObject);

			curWeight = getWeightRatio(_containerObject, baseWeight);

			if (baseWeight != unlimitedCapacity) {
				Native::sprintf_s(buf, "%s %d/%d", WEIGHT_HINT, curWeight, baseWeight);
				g_vm->_mouseInfo->setText(buf);
			} else
				g_vm->_mouseInfo->setText(UNK_WEIGHT_HINT);
		} else if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
		}
	}
}

APPFUNC(cmdBulkInd) {
	gWindow         *win = nullptr;
	GameObject      *_containerObject = nullptr;


	if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kEnter) {
			const   int bufSize     = 40;
			uint16  baseBulk    = 100;
			char    buf[bufSize];
			int     curBulk;

			win = ev.panel->getWindow();        // get the window pointer

			assert(win);

			// is it something other than the brother's indicators?
			if (ev.panel->_id > 1) {
				_containerObject = (GameObject *)win->_userData;
			} else {
				_containerObject = (GameObject *)g_vm->_playerList[getCenterActorPlayerID()]->getActor();
			}

			assert(_containerObject);

			curBulk = getBulkRatio(_containerObject, baseBulk);

			if (baseBulk != unlimitedCapacity) {
				Native::sprintf_s(buf, "%s %d/%d", BULK_HINT, curBulk, baseBulk);
				g_vm->_mouseInfo->setText(buf);
			} else
				g_vm->_mouseInfo->setText(UNK_BULK_HINT);
		} else if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
		}
	}
}

APPFUNC(cmdManaInd) {
	if (ev.eventType == kEventMouseMove) {
		if (ev.value != GfxCompImage::kLeave) {
			const   int BUF_SIZE = 64;
			char    textBuffer[BUF_SIZE];
			int     manaType = -1;
			int     numManaRegions = ManaIndicator->getNumManaRegions();
			int     i;
			int     curMana = 0, baseMana = 0;
			PlayerActor *player             = g_vm->_playerList[getCenterActorPlayerID()];
			ActorAttributes *stats          = player->getEffStats();
			ActorAttributes baseStatsRef    = player->getBaseStats();
			Point16 pos = ev.mouse;

			pos.x += ManaIndicator->getExtent().x;
			pos.y += ManaIndicator->getExtent().y;

			for (i = 0; i < numManaRegions; i++) {
				Rect16 regionRect = ManaIndicator->getManaRegionRect(i);

				if (regionRect.ptInside(pos)) {
					manaType = i;
					break;
				}
			}

			if (manaType != -1) {
				curMana     = stats->mana(clamp(0, manaType, numManaRegions));
				baseMana    = baseStatsRef.mana(clamp(0, manaType, numManaRegions));
			}

			switch (manaType) {
			case 0:
				Native::sprintf_s(textBuffer, "%s %d/%d", RED_MANA, curMana, baseMana);
				break;

			case 1:
				Native::sprintf_s(textBuffer, "%s %d/%d", ORANGE_MANA, curMana, baseMana);
				break;

			case 2:
				Native::sprintf_s(textBuffer, "%s %d/%d", YELLOW_MANA, curMana, baseMana);
				break;

			case 3:
				Native::sprintf_s(textBuffer, "%s %d/%d", GREEN_MANA, curMana, baseMana);
				break;

			case 4:
				Native::sprintf_s(textBuffer, "%s %d/%d", BLUE_MANA, curMana, baseMana);
				break;

			case 5:
				Native::sprintf_s(textBuffer, "%s %d/%d", VIOLET_MANA, curMana, baseMana);
				break;

			case -1:
				textBuffer[0] = 0;
				textBuffer[1] = 0;
				break;

			default:
				assert(false);   // should never get here
				break;
			}

			// set the text in the cursor
			g_vm->_mouseInfo->setText(textBuffer);
		} else
			g_vm->_mouseInfo->setText(nullptr);
	}
}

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

void gArmorIndicator::setValue(PlayerActorID brotherID) {
	Actor *bro = g_vm->_playerList[brotherID]->getActor();
	bro->totalArmorAttributes(_attr);
	invalidate();
}

// getCurrentCompImage() is virtual function that should return
// the current image to be displayed (to be used across all sub-classes)
void gArmorIndicator::drawClipped(gPort &port,
                                  const Point16 &offset,
                                  const Rect16 &r) {
	if (!_extent.overlap(r))    return;

	SAVE_GPORT_STATE(port);

	// get the current image
	void *dispImage = getCurrentCompImage();

	// make sure the image is valid
	if (dispImage) {
		// will part of this be drawn on screen?
		if (_extent.overlap(r)) {
			char buf[8];

			// offset the image?
			Point16 pos(_extent.x - offset.x,
			            _extent.y - offset.y
			           );
			// draw the compressed image
			if (isGhosted()) {
				drawCompressedImageGhosted(port, pos, dispImage);
				return;
			} else drawCompressedImage(port, pos, dispImage);

			// draw the armor numebrs
			port.setFont(&Helv11Font);
			port.setColor(11);                   // set color to white
			port.setStyle(kTextStyleThickOutline);
			port.setOutlineColor(24);                // set outline color to black
			port.setMode(kDrawModeMatte);

			if (_attr.damageAbsorbtion == 0 && _attr.defenseBonus == 0)
				Native::sprintf_s(buf, "-");
			else if (_attr.damageDivider > 1)
				Native::sprintf_s(buf, "%d/%d", _attr.damageAbsorbtion, _attr.damageDivider);
			else Native::sprintf_s(buf, "%d", _attr.damageAbsorbtion);

			port.drawTextInBox(buf, -1, Rect16(pos.x, pos.y, _extent.width, _extent.height),
			                   kTextPosRight | kTextPosHigh, Point16(0,  2));

			if (_attr.damageAbsorbtion == 0 && _attr.defenseBonus == 0)
				Native::sprintf_s(buf, "-");
			else Native::sprintf_s(buf, "%d", _attr.defenseBonus);
			port.drawTextInBox(buf, -1, Rect16(pos.x, pos.y, _extent.width, _extent.height),
			                   kTextPosRight | kTextPosLow, Point16(0,  2));
		}
	}
}

void gEnchantmentDisplay::drawClipped(gPort &port, const    Point16 &offset, const Rect16 &r) {
	Point16     pos(_extent.x + _extent.width - 10, _extent.y + 1);

	pos += offset;

	if (!_extent.overlap(r)) return;

	for (int i = 0; i < iconCount; i++) {
		if (_iconFlags[i]) {
			Sprite      *sp = mentalSprites->sprite(i + 162);

			pos.x -= sp->size.x + 2;
			DrawSprite(port, pos, sp);
		}
	}
}

void gEnchantmentDisplay::pointerMove(gPanelMessage &msg) {
	if (msg._pointerLeave) {
		g_vm->_mouseInfo->setText(nullptr);
	} else {
		int16       x = _extent.width - 10;

		setMousePoll(true);
		setValue(getCenterActorPlayerID());

		for (int i = 0; i < iconCount; i++) {
			if (_iconFlags[i]) {
				Sprite      *sp = mentalSprites->sprite(i + 162);

				x -= sp->size.x + 2;
				if (msg._pickPos.x >= x) {
					// set the text in the cursor
					char    buf[128];

					if (_iconFlags[i] == 255)
					Native::sprintf_s(buf, "%s", Native::ui(enchantmentNames[i], true));
				else Native::sprintf_s(buf, "%s : %d", Native::ui(enchantmentNames[i], true), _iconFlags[i]);
					g_vm->_mouseInfo->setText(buf);
					return;
				}
			}
		}
	}
}

// Keep the original display mapping separate from effect iteration.
static void recordEnchantmentIcon(uint8 *flags, uint16 enchantment, uint8 duration) {
	struct Mapping {
		uint16 type, subtype;
		uint8 positive, negative;
	};
	static const Mapping mappings[] = {
	    {kEffectAttrib, kSkillIDBludgeon, iconSurestrike, iconClumsy},
	    {kEffectAttrib, kSkillIDSwordcraft, iconSurestrike, iconClumsy},
	    {kEffectAttrib, kSkillIDAgility, iconInnerBalance, iconClumsy},
	    {kEffectAttrib, kSkillIDBrawn, iconBattleFever, iconBattleFever},
	    {kEffectResist, kDamageImpact, iconResistImpact, iconResistImpact},
	    {kEffectResist, kDamageSlash, iconResistSlash, iconResistSlash},
	    {kEffectResist, kDamageProjectile, iconResistProjectile, iconResistProjectile},
	    {kEffectResist, kDamageFire, iconResistFire, iconResistFire},
	    {kEffectResist, kDamageAcid, iconResistAcid, iconResistAcid},
	    {kEffectResist, kDamageHeat, iconResistHeat, iconResistHeat},
	    {kEffectResist, kDamageCold, iconResistCold, iconResistCold},
	    {kEffectResist, kDamageLightning, iconResistLightning, iconResistLightning},
	    {kEffectResist, kDamagePoison, iconResistPoison, iconResistPoison},
	    {kEffectResist, kDamageMental, iconResistPsionic, iconResistPsionic},
	    {kEffectResist, kDamageDirMagic, iconResistDirectMagic, iconResistDirectMagic},
	    {kEffectImmune, kDamageImpact, iconIronskin, iconIronskin},
	    {kEffectImmune, kDamageSlash, iconIronskin, iconIronskin},
	    {kEffectImmune, kDamageFire, iconImmuneFire, iconImmuneFire},
	    {kEffectImmune, kDamageAcid, iconImmuneAcid, iconImmuneAcid},
	    {kEffectImmune, kDamageHeat, iconImmuneHeat, iconImmuneHeat},
	    {kEffectImmune, kDamageCold, iconImmuneCold, iconImmuneCold},
	    {kEffectImmune, kDamageLightning, iconImmuneLightning, iconImmuneLightning},
	    {kEffectImmune, kDamagePoison, iconImmunePoison, iconImmunePoison},
	    {kEffectImmune, kDamageMental, iconImmunePsionic, iconImmunePsionic},
	    {kEffectOthers, kActorPoisoned, iconPoisoned, iconPoisoned},
	    {kEffectOthers, kActorDiseased, iconPoisoned, iconPoisoned},
	    {kEffectOthers, kActorFear, iconAfraid, iconAfraid},
	    {kEffectOthers, kActorParalyzed, iconParalysed, iconParalysed},
	    {kEffectOthers, kActorSlowFall, iconCushionAir, iconCushionAir},
	    {kEffectOthers, kActorImmobile, iconConstrained, iconConstrained},
	    {kEffectOthers, kActorSeeInvis, iconSoulSight, iconSoulSight},
	    {kEffectOthers, kActorInvisible, iconInvisible, iconInvisible},
	    {kEffectOthers, kActorUndetectable, iconNumbscent, iconNumbscent},
	    {kEffectOthers, kActorDetPoison, iconDetectPoison, iconDetectPoison},
	    {kEffectOthers, kActorNoDrain, iconNetherWard, iconNetherWard},
	    {kEffectOthers, kActorWaterBreathe, iconSeawalk, iconSeawalk},
	    {kEffectOthers, kActorRepelEvil, iconProtectEvil, iconProtectEvil},
	};
	const auto type = getEnchantmentType(enchantment);
	const auto subtype = getEnchantmentSubType(enchantment);
	for (const auto &mapping : mappings) {
		if (mapping.type != type || mapping.subtype != subtype)
			continue;
		const auto icon =
		    getEnchantmentAmount(enchantment) > 0 ? mapping.positive : mapping.negative;
		flags[icon] = duration;
		return;
	}
}

static void recordEquipmentIcons(uint8 *flags, const ProtoObj &proto) {
	struct Mapping {
		uint8 immunityBit, immuneIcon, resistanceBit, resistIcon;
	};
	static const Mapping mappings[] = {
	    {kResistImpact, iconResistImpact, kResistImpact, iconResistImpact},
	    {kResistSlash, iconResistSlash, kResistSlash, iconResistSlash},
	    {kResistProjectile, iconResistProjectile, kResistProjectile, iconResistProjectile},
	    {kImmuneFire, iconImmuneFire, kResistFire, iconResistFire},
	    {kImmuneAcid, iconImmuneAcid, kResistAcid, iconResistAcid},
	    {kImmuneHeat, iconImmuneHeat, kResistHeat, iconResistHeat},
	    {kImmuneCold, iconImmuneCold, kResistCold, iconResistCold},
	    {kImmuneLightning, iconImmuneLightning, kResistLightning, iconResistLightning},
	    {kImmunePoison, iconImmunePoison, kResistPoison, iconResistPoison},
	    {kImmuneMental, iconImmunePsionic, kResistMental, iconResistPsionic},
	    {kResistDirMagic, iconResistDirectMagic, kResistDirMagic, iconResistDirectMagic},
	};
	for (const auto &mapping : mappings) {
		if (proto.immunity & (1 << mapping.immunityBit))
			flags[mapping.immuneIcon] = 255;
		else if (proto.resistance & (1 << mapping.resistanceBit))
			flags[mapping.resistIcon] = 255;
	}
}

void gEnchantmentDisplay::setValue(PlayerActorID pID) {
	Actor           *a = g_vm->_playerList[pID]->getActor();
	uint8           newIconFlags[iconCount];
	EnchantmentIterator iter(a);
	ContainerIterator   cIter(a);

	GameObject *obj = nullptr;

	memset(newIconFlags, 0, sizeof newIconFlags);

	/*
	x   iconHaste,
	    iconFirewalk,
	x   iconAdrenalFervor,
	x   iconShadowWalk,
	    iconSunWard,
	    iconSpellBarrier,
	*/

	for (ObjectID id1 = iter.first(&obj); id1 != Nothing; id1 = iter.next(&obj)) {
		uint16 enchantmentID = obj->getExtra();
		uint8   duration = obj->getHitPoints();             // get hitpoints of enchant

		recordEnchantmentIcon(newIconFlags, enchantmentID, duration);
	}

	while (cIter.next(&obj)) {
		ProtoObj        *proto = obj->proto();
		uint16          cSet = proto->containmentSet();

		if ((cSet & (ProtoObj::kIsArmor | ProtoObj::kIsWeapon | ProtoObj::kIsWearable))
		        &&  proto->isObjectBeingUsed(obj)) {
			recordEquipmentIcons(newIconFlags, *proto);
		}
	}

	//  Compute icon flags for resistances and immunities

#if 0
	enum effectOthersTypes {
		// Movement flags
		o   kActorNoncorporeal   = 1,    // The creature can walk through things
		x   kActorWaterBreathe   = 2,    // death spell
		x   kActorSlowFall       = 3,    // the creature is not harmed by falling (but falls none the less)
		-   kActorLevitate       = 4,    // flying with no height control ?
		-   kActorFlying         = 5,    // the creature flys
		// speed flags
		-   kActorFastMove       = 6,    //
		-   kActorFastAttack     = 7,    //
		kActorSlowAttack     = 8,    // come... back... here... lit... tle... bun... ny...
		x   actorSlowMove       = 9,    // I thought I told you to leave the piano at home
		// ill effects
		-   kActorAsleep         = 10,   // Zzzzzzzzzzz
		x   kActorParalyzed      = 11,   // the creature can't move an inch
		x   kActorFear           = 12,   // run away! run away
		x   kActorDiseased       = 13,   // cannot heal
		x   kActorPoisoned       = 14,   // death spell
		// perception & perceivability flags
		x   kActorBlind          = 15,   // can't see
		x   kActorSeeInvis       = 16,   // can see invisible
		-   kActorClairvoyant    = 17,  // unknown effects
		x   kActorInvisible      = 18,   // is invisible
		x   kActorUndetectable   = 19,   // can't be seen, smelled
		x   kActorDetPoison      = 20,   // poison things glow green
		// flags preventing changes to other flags
		kActorNoEnchant      = 21,   // no bad enchantments
		x   kActorNoDrain        = 22,   // no mana / food drains
		// flags that make things run away
		x   kActorRepelEvil      = 23,   // death spell
		x   kActorRepelGood      = 24,   // death spell
		x   kActorRepelUndead    = 25,   // death spell
		// dead or moved flags
//		actorMapping        =15,    //
//		actorLandWalk       =0 ,    // someone else had this I have no idea what it is
//		actorFloat          =2 ,    // the creature can travel through malts shakes & sundaes
		kActorWaterWalk,          // can walk on water (same as float ?)
//		actorPanic          =13,    // creature takes off randomly
//		actorSpotHidden     =17,    // can see hidden
//		actorDetTraps       =22,    // traps glow green
//		actorFlameAura      =23,    // has a flaming aura
//		actorDead           =25,    // death spell
	};
#endif

	//  If icon flags changed, then redraw the control.

	if (memcmp(_iconFlags, newIconFlags, sizeof _iconFlags)) {
		memcpy(_iconFlags, newIconFlags, sizeof _iconFlags);
		invalidate();
	}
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
