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
extern gPanelList *trioControls, *indivControls;
extern const uint32 imageGroupID;
extern const uint32 containerGroupID;
extern BackWindow *mainWindow;
extern bool sidebarLayoutApplied;
APPFUNC(cmdManaInd);
APPFUNC(cmdMassInd);
APPFUNC(cmdBulkInd);

// Header layout used by the original compressed UI resources.
struct ImageHeader {
	Point16 size;
	int16 compress;
	int8 data[2];
};

// The original portrait names are part of the compressed artwork.
class LocalizedNamePlate : public GfxCompImage {
	struct Letter {
		bool fromPhillip;
		int x, width;
		bool acute = false, isF = false;
	};
	struct LetterPosition {
		int destination, layer;
		byte color;
	};
	static bool letterInk(const std::vector<byte> &source, const Letter &letter, int x, int y) {
		bool ink = source[y * 65 + letter.x + x] == 10;
		// P supplies F's stem and crossbars; remove its bowl sides.
		if (letter.isF && (y == 5 || y == 6) && x >= 2)
			ink = false;
		if (letter.acute && ((y == 2 && x >= 4) || (y == 3 && x >= 3 && x <= 4)))
			ink = true;
		return ink;
	}
	static void paintLetter(std::vector<byte> &pixels, const std::vector<byte> &source,
							const Letter &letter, LetterPosition position) {
		const auto [destination, layer, color] = position;
		for (int y = 2; y < 13; ++y) {
			for (int x = 0; x < letter.width; ++x) {
				const bool ink = letterInk(source, letter, x, y);
				const int dx = destination + x - layer, dy = y + layer;
				if (ink && dx >= 2 && dx < 64 && dy < 15)
					pixels[dy * 65 + dx] = color;
			}
		}
	}
	void drawClipped(gPort &port, const Point16 &offset, const Rect16 &clip) override {
		void *image = getCurrentCompImage();
		if (Native::language() != Native::Language::Czech || image == namePlateImages[2]) {
			GfxCompImage::drawClipped(port, offset, clip);
			return;
		}
		if (!image || !_extent.overlap(clip))
			return;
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

		const Letter julianLetters[] = {{false, 15, 6}, {false, 22, 6},		  {false, 29, 3},
										{false, 34, 2}, {false, 38, 6, true}, {false, 46, 6}};
		const Letter filipLetters[] = {
			{true, 14, 6, false, true}, {true, 30, 2}, {true, 34, 3}, {true, 44, 2}, {true, 48, 6}};
		const bool first = image == namePlateImages[0];
		const Letter *letters = first ? julianLetters : filipLetters;
		const int count = first ? ARRAYSIZE(julianLetters) : ARRAYSIZE(filipLetters);
		int width = -2;
		for (int i = 0; i < count; ++i)
			width += letters[i].width + 2;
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

GfxCompImage *createLocalizedNamePlate(gPanelList &list, const Rect16 &box, void *image) {
	return new LocalizedNamePlate(list, box, image, 0, nullptr);
}

CPlaqText::CPlaqText(gPanelList     &list,
                     const Rect16  &box,
                     const char    *msg,
                     gFont         *font,
                     int16         textPos,
                     textPallete   &pal,
                     int16         ident,
                     AppFunc       *cmd)
	: gControl(list, box, msg, ident, cmd) {
	msg = Native::ui(msg);
	if (strlen(msg) < kBufSize) {
		Native::strcpy_s(_lineBuf, msg);
	} else {
		*_lineBuf = '\0';
	}

	_textFacePal     = pal;
	_buttonFont      = Native::localizedFont(font, Native::language());
	_textRect        = box;
	_textPosition    = textPos;
	_oldFont         = nullptr;
	if (!strchr(msg, '\n'))
		Native::checkTextFit(msg, _buttonFont, box.width - 2, box.height, 0, "plaque");
}

void CPlaqText::setLocalizedCaption(const char *source, gFont *originalFont) {
	const char *text = Native::ui(source, true);
	Native::strlcpy(_lineBuf, text, kBufSize);
	_buttonFont = Native::localizedFont(originalFont, Native::language());
	Native::checkTextFit(text, _buttonFont, _extent.width - 2, _extent.height, 0, "plaque");
}

void CPlaqText::enable(bool abled) {
	gPanel::enable(abled);
}

void CPlaqText::invalidate(Rect16 *) {
	_window.update(_extent);
}

void CPlaqText::draw() {
	gPort           &port = _window._windowPort;
	Rect16          rect = _window.getExtent();


	// save pen color, etc.
	SAVE_GPORT_STATE(port);
	_oldFont = port._font;

	// setup the port
	port.setMode(kDrawModeMatte);
	port.setFont(_buttonFont);

	g_vm->_pointer->hide(port, _extent);              // hide mouse pointer
	drawClipped(port, Point16(0, 0), Rect16(0, 0, rect.width, rect.height));
	g_vm->_pointer->show(port, _extent);              // show mouse pointer

	// reset the old font
	port.setFont(_oldFont);
}

void CPlaqText::drawClipped(gPort &port,
                            const Point16 &offset,
                            const Rect16 &r) {
	if (_extent.overlap(r)) {
		if (*_lineBuf) {
			_textRect = _extent;
			_textRect.x -= offset.x;
			_textRect.y -= offset.y;


			writePlaqText(port, _textRect, _buttonFont, _textPosition, _textFacePal, _selected, "%s", _lineBuf);
		}
	}
}

/* ===================================================================== *
    Portrait control class
 * ===================================================================== */

CPortrait::CPortrait(GfxMultCompButton **portraits,
                     GfxMultCompButton *indivPort,
                     const uint16 numPorts,
                     uint16 numBrothers) {     // numBrothers = post 1
	// do some checking
	assert(portraits);
	assert(indivPort);

	for (uint16 i = 0; i < numBrothers; i++) {
		assert(portraits[i]);
	};

	_buttons     = portraits;    // set the pointer for class
	_indivButton = indivPort;    // set the individual portrait
	_numButtons  = numPorts;     // number of buttons per pointer
	_numViews    = numBrothers;  // number of pointers for whole array

	// start off in a normal facial state
	for (uint16 i = 0; i < _numViews + 1; i++) {
		_currentState[i] = kPortraitNormal;
	}
}

void CPortrait::setPortrait(uint16 brotherID) {
	assert(brotherID < _numViews + 1);

	// tell button to select and display new image
	if (brotherID == kUiIndiv) {
		WriteStatusF(4, " Brother id %d", brotherID);

		_indivButton->setCurrent(_currentState[brotherID]);
		_indivButton->invalidate();
	} else {
		_buttons[brotherID]->setCurrent(_currentState[brotherID]);
		_buttons[brotherID]->invalidate();
	}
}

void CPortrait::set(uint16 brotherID, PortraitType type) {
	_currentState[brotherID] = type;

	setPortrait(brotherID);
}

void CPortrait::ORset(uint16 brotherID, PortraitType type) { // brotherID = post 0
	assert(brotherID < _numViews + 1);

	if (type == _currentState[brotherID]) {
		_currentState[brotherID] = kPortraitNormal;
	} else {
		_currentState[brotherID] = type;
	}

	// set this button to the new state
	setPortrait(brotherID);
}

static void appendActorState(char *buf, int8 size, const char *state) {
	if (buf[0] != '\0')
		Native::strlcat(buf, ", ", size);
	Native::strlcat(buf, state, size);
}

static void describeActorMood(char *buf, int8 size, PlayerActor *pa) {
	Actor *a = pa->getActor();
	const char *asleepStr = ASLEEP_STATE;
	const char *paralysedStr = PARALY_STATE;
	const char *blindStr = BLIND_STATE;
	const char *afraidStr = AFRAID_STATE;
	const char *angryStr = ANGRY_STATE;
	if (a->_enchantmentFlags & (1 << kActorAsleep)) {
		Native::strlcat(buf, asleepStr, size);
	} else if (a->_enchantmentFlags & (1 << kActorParalyzed)) {
		Native::strlcat(buf, paralysedStr, size);
	} else if (a->_enchantmentFlags & (1 << kActorBlind)) {
		Native::strlcat(buf, blindStr, size);
	} else if (a->_enchantmentFlags & (1 << kActorFear)) {
		Native::strlcat(buf, afraidStr, size);
	} else if (pa->isAggressive()) {
		Native::strlcat(buf, angryStr, size);
	}
}

void CPortrait::getStateString(char buf[], int8 size, uint16 brotherID) {
	const char *asleepStr         = ASLEEP_STATE;
	const char *paralysedStr      = PARALY_STATE;
	const char *blindStr          = BLIND_STATE ;
	const char *afraidStr         = AFRAID_STATE;
	const char *angryStr          = ANGRY_STATE ;
	const char *badlyWoundedStr   = BADWND_STATE;
	const char *hurtStr           = HURT_STATE  ;
	const char *poisonedStr       = POISON_STATE;
	const char *diseasedStr       = DISEAS_STATE;
	const char *normalStr         = NORMAL_STATE;
	static char commaStr[]          = ", ";

	PlayerActor     *pa = getPlayerActorAddress(brotherID);
	Actor           *a = pa->getActor();
	ActorAttributes &stats = pa->getBaseStats();

	buf[size - 1] = '\0';

	if (a->isDead()) {
		Native::strlcpy(buf, DEAD_STATE, size);
		return;
	}

	buf[0] = '\0';

	describeActorMood(buf, size, pa);

	if (stats.vitality >= a->_effectiveStats.vitality * 3) {
		appendActorState(buf, size, badlyWoundedStr);
	} else if (stats.vitality * 2 > a->_effectiveStats.vitality * 3) {
		appendActorState(buf, size, hurtStr);
	}

	if (a->_enchantmentFlags & (1 << kActorPoisoned)) {
		appendActorState(buf, size, poisonedStr);
	} else if (a->_enchantmentFlags & (1 << kActorDiseased)) {
		appendActorState(buf, size, diseasedStr);
	}

	if (buf[0] == '\0')	// strlen(buf) == 0
		Native::strlcat(buf, normalStr, size);
}

/* ===================================================================== *
   status line gadget
 * ===================================================================== */

// status line class
CStatusLine::CStatusLine(gPanelList         &list,
                         const Rect16    &box,
                         const char            *msg,
                         gFont           *font,
                         int16           textPos,
                         textPallete     pal,
                         int32           /*frameTime*/,
                         int16           ident,
                         AppFunc         *cmd) :
	CPlaqText(list, box, msg, font, textPos, pal, ident, cmd) {

	_lineDisplayed = false;
	_queueHead = _queueTail = 0;
	_statusFont = font;

	for (int i = 0; i < ARRAYSIZE(_lineQueue); i++) {
		_lineQueue[i].frameTime = 0;
	}
	_waitAlarm._basetime = _waitAlarm._duration = 0;
	_minWaitAlarm._basetime = _minWaitAlarm._duration = 0;
}

CStatusLine::~CStatusLine() = default;

void CStatusLine::setLine(char *msg, uint32 frameTime) { // frametime def
	setLocalizedLine(Native::LocalizedMessage::text({}, msg), frameTime);
}

void CStatusLine::setLocalizedLine(const Native::LocalizedMessage &message, uint32 frameTime) {
	uint8       newHead = bump(_queueHead);

	if (newHead != _queueTail) {
		_lineQueue[_queueHead].frameTime = frameTime;
		_lineQueue[_queueHead].message = message;
		_queueHead = newHead;
	}
}

void CStatusLine::refreshLanguage() {
	_buttonFont = Native::localizedFont(_statusFont, Native::language());
	if (_lineDisplayed) {
		const Native::String text = _displayedMessage.render(Native::language());
		if (text.size() >= kBufSize)
			Native::reportTextOverflow("status text buffer", text.size(), 1, kBufSize - 1, 1);
		Native::strlcpy(_lineBuf, text.c_str(), kBufSize);
		_window.update(_extent);
	}
}

void CStatusLine::experationCheck() {
	if (_lineDisplayed
	        && (_waitAlarm.check()
	            || (_queueTail != _queueHead && _minWaitAlarm.check()))) {
		enable(false);
		_window.update(_extent);

		_lineDisplayed = false;
	}

	if (!_lineDisplayed && _queueTail != _queueHead) {
		// enable the control
		enable(true);

		// set up the time for this message
		_waitAlarm.set(_lineQueue[_queueTail].frameTime);
		_minWaitAlarm.set(_lineQueue[_queueTail].frameTime / 5);

		// copy up to the buffer's size in chars
		_displayedMessage = _lineQueue[_queueTail].message;
		_buttonFont = Native::localizedFont(_statusFont, Native::language());
		const Native::String text = _displayedMessage.render(Native::language());
		if (text.size() >= kBufSize)
			Native::reportTextOverflow("status text buffer", text.size(), 1, kBufSize - 1, 1);
		Native::strlcpy(_lineBuf, text.c_str(), kBufSize);
		_lineBuf[kBufSize - 1] = '\0';

		// Release the owned inputs after copying the active message.
		_lineQueue[_queueTail].message = {};

		//  bump the queue tail
		_queueTail = bump(_queueTail);

		// draw the new textline
		_window.update(_extent);

		_lineDisplayed = true;
	}
}

void CStatusLine::clear() {
	enable(false);
	_window.update(_extent);
	_lineDisplayed = false;
	_displayedMessage = {};
	while (_queueTail != _queueHead) {
		_lineQueue[_queueTail].message = {};
		_queueTail = bump(_queueTail);
	}

	_queueHead = _queueTail = 0;
}

/* ===================================================================== *
    CMassWeightInterface: mass and weight allowence indicators
 * ===================================================================== */

bool CMassWeightIndicator::_bRedraw;

// Extend the original two-medallion strip with another copy of its internal joint.
// Only the ready-panel frame changes; container windows keep their original artwork.
class JoinedCarryBackground : public GfxCompImage {
	byte _joined[88 * 43]{};
public:
	JoinedCarryBackground(gPanelList &panel, const Rect16 &box, void *image)
	    : GfxCompImage(panel, box, image, kUiIndiv, nullptr) {
		gPixelMap map;
		map._size = Point16(88, 43);
		map._data = _joined;
		gPort temporary;
		temporary.setMap(&map);
		drawCompressedImage(temporary, Point16(0, 0), image);
		// The next medallion begins 45 pixels after the first. Replace the outer left
		// border with its inner counterpart, stopping before the mass pie at x=8.
		for (int y = 0; y < 43; ++y)
			for (int x = 0; x < 8; ++x)
				_joined[y * 88 + x] = _joined[y * 88 + 45 + x];
	}
	void drawClipped(gPort &port, const Point16 &offset, const Rect16 &clip) override {
		if (!sidebarLayoutApplied) {
			GfxCompImage::drawClipped(port, offset, clip);
			return;
		}
		if (!_extent.overlap(clip)) return;
		SAVE_GPORT_STATE(port);
		gPixelMap image;
		image._size = Point16(88, 43);
		image._data = _joined;
		port.setMode(kDrawModeMatte);
		port.bltPixels(image, 0, 0, _extent.x - offset.x, _extent.y - offset.y, 88, 43);
	}
};

CMassWeightIndicator::CMassWeightIndicator(gPanelList *panel, const Point16 &pos, uint16 type, bool death) {

	// set up the position of this indicator
	_backImagePos    = pos;
	_massPiePos      = _backImagePos;
	_bulkPiePos      = _backImagePos;

	_massPiePos.x    += kMassPieXOffset;
	_massPiePos.y    += kMassPieYOffset;
	_bulkPiePos.x    += kBulkPieXOffset;
	_bulkPiePos.y    += kBulkPieYOffset;

	_bRedraw         = true; // this MUST be true or the indicators will not draw the first time

	// attach the resource context
	_containerRes = resFile->newContext(containerGroupID, "container context");

	// setup mass/bulk indicator imagery
	if (death) {
		_massBulkImag = g_vm->_imageCache->requestImage(_containerRes, MKTAG('D', 'J', 'B', kMassBulkResNum));

		_pieIndImag = loadImageRes(_containerRes, kPieIndResNum, kNumPieIndImages, 'D', 'A', 'J');
	} else {

		_massBulkImag = g_vm->_imageCache->requestImage(_containerRes, MKTAG('G', 'J', 'B', kMassBulkResNum));

		_pieIndImag = loadImageRes(_containerRes, kPieIndResNum, kNumPieIndImages, 'G', 'A', 'J');
	}

	// attach controls to the indivControls panel
	// these butttons will get deactivated along with the panel
	_pieMass = new GfxCompImage(*panel,
	                                       Rect16(_massPiePos.x, _massPiePos.y, kPieXSize, kPieYSize),
	                                       _pieIndImag,
	                                       kNumPieIndImages,
	                                       0,
	                                       type,
	                                       cmdMassInd);

	_pieBulk = new GfxCompImage(*panel,
	                                       Rect16(_bulkPiePos.x, _bulkPiePos.y, kPieXSize, kPieYSize),
	                                       _pieIndImag,
	                                       kNumPieIndImages,
	                                       0,
	                                       type,
	                                       cmdBulkInd);

	// mass/bulk back image
	const Rect16 background(_backImagePos.x, _backImagePos.y, kBackImageXSize, kBackImageYSize);
	if (type == 1 && !death)
		new JoinedCarryBackground(*panel, background, _massBulkImag);
	else
		new GfxCompImage(*panel, background, _massBulkImag, kUiIndiv, nullptr);

	// release resource context
	if (_containerRes) {
		resFile->disposeContext(_containerRes);
		_containerRes = nullptr;
	}

	_currentMass = 0;
	_currentBulk = 0;

	// if this is something other then the ready containers
	if (type > 1) {
		_containerObject = (GameObject *)panel->_userData;
	} else {
		_containerObject = nullptr;
	}

	g_vm->_indList.push_back(this);
}

CMassWeightIndicator::~CMassWeightIndicator() {
	g_vm->_indList.remove(this);

	unloadImageRes(_pieIndImag, kNumPieIndImages);
	g_vm->_imageCache->releaseImage(_massBulkImag);
}

/*****************************************************************************
** Method: recalculate()
** Description: This will recalculate the values to be displayed for the
**              mass and bulk of the current ( single mode ) player
**/
void CMassWeightIndicator::recalculate() {
	assert(_pieMass);
	assert(_pieBulk);

	uint16 mass = getMassPieDiv();
	uint16 bulk = getBulkPieDiv();
	uint16 retMass, retBulk;


	if (_containerObject) {
		setMassPie(retMass = getWeightRatio(_containerObject, mass, false));
		setBulkPie(retBulk = getBulkRatio(_containerObject, bulk, false));
	} else {
		setMassPie(retMass = getWeightRatio(g_vm->_playerList[getCenterActorPlayerID()]->getActor(), mass, false));
		setBulkPie(retBulk = getBulkRatio(g_vm->_playerList[getCenterActorPlayerID()]->getActor(), bulk, false));
	}
}

/*****************************************************************************
** Method: update()
** Description: This will call recalculate and then invalidate the entire
**              weight/bulk control ( so it refreshes )
**/
void CMassWeightIndicator::update() {
	if (_bRedraw == true) {
		for (Native::List<CMassWeightIndicator *>::iterator it = g_vm->_indList.begin(); it != g_vm->_indList.end(); ++it) {
			(*it)->recalculate();
			(*it)->invalidate();
		}

		_bRedraw = false;
	}
}

/* ===================================================================== *
    CManaIndicator: magic stuff indicator
 * ===================================================================== */

// setup the mana color tables
static uint8 manaColorMap[CManaIndicator::kManaNumManaTypes][CManaIndicator::kResNumManaColors + 9] = {
	// each row has 9 leading zero's to acount for windows colors
	{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x74, 0x73, 0x72, 0x80, 0x84, 0x83, 0x82, 0x82, 0x81, 0x81, 0xF4, 0xE9 }, // Red

	{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x74, 0x73, 0x72, 0x78, 0x77, 0x76, 0x75, 0x6B, 0x6A, 0x69, 0x3A, 0x39 }, // Orange

	{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x64, 0x63, 0x62, 0x61, 0x60, 0x5F, 0x5E, 0x5D, 0x5C, 0x5B, 0x5A, 0x59 }, // Yellow

	{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0xE8, 0xE7, 0xE6, 0xE5, 0xE4, 0xE3, 0xE2, 0xE1, 0xE0, 0xDF, 0xDE, 0xC9 }, // Green

	{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0xA0, 0x9F, 0x9E, 0xB2, 0xB1, 0xB0, 0xAF, 0xAE, 0xAD, 0xAC, 0xAA, 0xA9 }, // Blue

	{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0xA0, 0x98, 0x97, 0x96, 0x95, 0x94, 0x93, 0x93, 0x92, 0x92, 0x91, 0x0C }  // Violet
};


CManaIndicator::CManaIndicator(gPanelList &list) : GfxCompImage(list,
	        Rect16(kAreaX, kAreaY, kAreaXSize, kAreaYSize),
	        nullptr,
	        0,
	        cmdManaInd) {
	assert(resFile);

	// init the resource handle with the mana resource group
	_resContext  = resFile->newContext(MKTAG('M', 'A', 'N', 'A'), "mana context");

	// load star images
	_starImages = loadImageRes(_resContext, kResStarResNum, kResNumStars, 'S', 'T', 'A');

	// load in the ring images
	_ringImages = loadImageRes(_resContext, kResRingResNum, kResNumRings, 'R', 'N', 'G');

	_backImage = g_vm->_imageCache->requestImage(_resContext, MKTAG('B', 'A', 'C', 'K'));

	_wellImage = g_vm->_imageCache->requestImage(_resContext, MKTAG('W', 'E', 'L', 'L'));

	// hmm this could be cleaner...
	_starRingEndPos[0] = Point16(kManaRedEndX,    kManaRedEndY);
	_starRingEndPos[1] = Point16(kManaOrangeEndX, kManaOrangeEndY);
	_starRingEndPos[2] = Point16(kManaYellowEndX, kManaYellowEndY);
	_starRingEndPos[3] = Point16(kManaGreenEndX,  kManaGreenEndY);
	_starRingEndPos[4] = Point16(kManaBlueEndX,   kManaBlueEndY);
	_starRingEndPos[5] = Point16(kManaVioletEndX, kManaVioletEndY);

	_starSizes[0] = Point16(kStar1XSize, kStar1YSize);
	_starSizes[1] = Point16(kStar2XSize, kStar2YSize);
	_starSizes[2] = Point16(kStar3XSize, kStar3YSize);
	_starSizes[3] = Point16(kStar4XSize, kStar4YSize);
	_starSizes[4] = Point16(kStar5XSize, kStar5YSize);
	_starSizes[5] = Point16(kStar6XSize, kStar6YSize);
	_starSizes[6] = Point16(kStar7XSize, kStar7YSize);

	_ringSizes[0] = Point16(kRing1XSize, kRing1YSize);
	_ringSizes[1] = Point16(kRing2XSize, kRing2YSize);
	_ringSizes[2] = Point16(kRing3XSize, kRing3YSize);
	_ringSizes[3] = Point16(kRing4XSize, kRing4YSize);
	_ringSizes[4] = Point16(kRing5XSize, kRing5YSize);
	_ringSizes[5] = Point16(kRing6XSize, kRing6YSize);
	_ringSizes[6] = Point16(kRing7XSize, kRing7YSize);


	// get rid of resource context
	resFile->disposeContext(_resContext);
	_resContext = nullptr;

	// set update checks to nominal values
	for (uint16 i = 0; i < kManaNumManaTypes; i++) {
		_currentMana[i]        = -1;
		_currentBaseMana[i]    = -1;
	}

	// init the save map
	_savedMap._size = Extent16(kAreaXSize, kAreaYSize);
	_savedMap._data = new uint8[_savedMap.bytes()];
}

CManaIndicator::~CManaIndicator() {
	// release images
	unloadImageRes(_starImages, kResNumStars);
	unloadImageRes(_ringImages, kResNumRings);

	// release back image
	g_vm->_imageCache->releaseImage(_backImage);
	g_vm->_imageCache->releaseImage(_wellImage);

	// release the saved map
	if (_savedMap._data)
		delete[] _savedMap._data;
}

// this method provides a rect for any of the six mana regions of the control
// region numbers:
//  -------
//  |0 1 2|
//  |3 4 5|
//  -------

Rect16 CManaIndicator::getManaRegionRect(int8 nRegion) {
	assert(nRegion >= 0 && nRegion < kManaNumManaRegions);

	int boxSizeX = kAreaXSize / 3;
	int boxSizeY = kAreaYSize / 2;

	static Rect16 manaRegionRects[kManaNumManaRegions] = {
		Rect16(kAreaX, kAreaY, boxSizeX, boxSizeY),
		Rect16(kAreaX + boxSizeX, kAreaY, boxSizeX, boxSizeY),
		Rect16(kAreaX + boxSizeX * 2, kAreaY, boxSizeX, boxSizeY),
		Rect16(kAreaX, kAreaY + boxSizeY, boxSizeX, boxSizeY),
		Rect16(kAreaX + boxSizeX, kAreaY + boxSizeY, boxSizeX, boxSizeY),
		Rect16(kAreaX + boxSizeX * 2, kAreaY + boxSizeY, boxSizeX, boxSizeY)
	};

	Rect16 r = manaRegionRects[nRegion];
	r.x = _extent.x + (r.x - kAreaX);
	return r;
}

void CManaIndicator::draw() {

	gPort           &port = _window._windowPort;


	// save pen color, etc.
	SAVE_GPORT_STATE(port);

	// setup the port
	port.setMode(kDrawModeMatte);

	g_vm->_pointer->hide(port, _extent);              // hide mouse pointer
	drawClipped(port, Point16(0, 0), Rect16(0, 0, kAreaXSize, kAreaYSize));
	g_vm->_pointer->show(port, _extent);              // show mouse pointer


}


static void combineManaPixels(gPixelMap &mixMap, gPixelMap &tempMap) {
	// now do a peusdo-log additive thing to the images
	uint8   *dst    = (uint8 *)mixMap._data;
	uint8   *src    = (uint8 *)tempMap._data;

	// get the least common dinominator for size ( should be equal )
	uint16  bufferSize  = MIN(mixMap.bytes(), tempMap.bytes());

	for (uint16 j = 0; j < bufferSize; j++) {
		// image bug fix/kludge
		if (dst[j] > 21) dst[j] = 10;
		if (src[j] > 21) src[j] = 10;

		// if the tempMap pixel is greater then zero
		if (src[j] != 0 && src[j] > dst[j]) {
			dst[j] += src[j] - dst[j];
		}

	}
}

void CManaIndicator::drawClipped(gPort &port,
                                 const Point16 &offset,
                                 const Rect16 &clipRect) {
	bool calcDraw;

	// Do an update to the mana star info if needed,
	// if not, do not draw stuff
	calcDraw = update(g_vm->_playerList[getCenterActorPlayerID()]);

	if (!calcDraw) {
		if (!_extent.overlap(clipRect)) return;

		// draw the saved image to the port
		port.setMode(kDrawModeMatte);
		port.bltPixels(_savedMap, 0, 0,
		               _extent.x - offset.x, _extent.y - offset.y,
		               kAreaXSize, kAreaYSize);

		// draw the frame
		drawCompressedImage(port, Point16(_extent.x - offset.x, _extent.y - offset.y), _backImage);

		// and finish
		return;
	}

	// otherwise continue with the update
	g_vm->_pointer->hide();

	// create a temporary gPort to blit stuff to
	gPort       tempPort;
	gPixelMap   ringMap, starMap, mixMap, tempMap;


	if (!NewTempPort(tempPort, kAreaXSize, kAreaYSize))
		return;

	// set the blit surface to a flat black
	memset(tempPort._map->_data, 24, tempPort._map->bytes());

	// draw the well
	drawCompressedImage(tempPort, Point16(kWellX, kWellY), _wellImage);

	// make a mixing plane and blank it
	mixMap._size = Extent16(kAreaXSize, kAreaYSize);
	mixMap._data = new uint8[mixMap.bytes()]();
	// make a temp plane and blank it
	tempMap._size = Extent16(kAreaXSize, kAreaYSize);
	tempMap._data = new uint8[tempMap.bytes()]();

	// clear out the blit surfaces
	memset(mixMap._data, 0, mixMap.bytes());
	memset(tempMap._data, 0, tempMap.bytes());

	// draw as glyph
	tempPort.setMode(kDrawModeMatte);

	// draw each star and ring with color remap
	for (uint16 i = 0; i < kManaNumManaTypes; i++) {
		// get the header for the image pointer passed
		ImageHeader *starHdr = (ImageHeader *)_starImages[_manaLines[i].starImageIndex];
		ImageHeader *ringHdr = (ImageHeader *)_ringImages[_manaLines[i].ringImageIndex];

		// set the buffer blit area to the image size
		starMap._size = starHdr->size;
		ringMap._size = ringHdr->size;

		// see if it's compressed
		if (starHdr->compress) {
			// allocation of the temp buffer
			starMap._data = new uint8[starMap.bytes()]();

			// if it is then upack it to spec'ed coords.
			unpackImage(&starMap, starMap._size.x, starMap._size.y, starHdr->data);
		} else starMap._data = (uint8 *)starHdr->data;

		// see if it's compressed
		if (ringHdr->compress) {
			// allocation of the temp buffer
			ringMap._data = new uint8[ringMap.bytes()]();

			// if it is then upack it to spec'ed coords.
			unpackImage(&ringMap, ringMap._size.x, ringMap._size.y, ringHdr->data);
		} else ringMap._data = (uint8 *)ringHdr->data;

		// now blit the rings to the mixing surface
		TBlit(&mixMap, &ringMap, _manaLines[i].ringPos.x, _manaLines[i].ringPos.y);
		TBlit(&tempMap, &starMap, _manaLines[i].starPos.x, _manaLines[i].starPos.y);

		combineManaPixels(mixMap, tempMap);

		// for each color index possible, match correct color value
		// at dest buffer
		compositePixels(
		    tempPort._map,
		    &mixMap,
		    0,
		    0,
		    manaColorMap[i]);

		// clear out the mixing surfaces
		memset(mixMap._data, 0, mixMap.bytes());
		memset(tempMap._data, 0, tempMap.bytes());

		// dispose the temporary gPixelMap
		if (starHdr->compress)
			delete[] starMap._data;
		if (ringHdr->compress)
			delete[] ringMap._data;
	}

	// save this frame
	TBlit(&_savedMap, tempPort._map, 0, 0);

	//  Blit the pixelmap to the main screen
	port.setMode(kDrawModeMatte);
	port.bltPixels(*tempPort._map, 0, 0,
	               _extent.x - offset.x, _extent.y - offset.y,
	               kAreaXSize, kAreaYSize);

	// now blit the frame on top of it all.
	drawCompressedImage(port, Point16(_extent.x - offset.x, _extent.y - offset.y), _backImage);

	// dispose of temporary pixelmap
	DisposeTempPort(tempPort);
	if (mixMap._data)
		delete[] mixMap._data;
	if (tempMap._data)
		delete[] tempMap._data;

	g_vm->_pointer->show();
}

bool CManaIndicator::needUpdate(PlayerActor *player) {
	assert(player);

	// get the ability scores for this character
	ActorAttributes *stats          = player->getEffStats();
	ActorAttributes baseStatsRef    = player->getBaseStats();
	int16           manaAmount;
	int16           baseManaAmount;
	uint16          i;

	// this could do more array checking, but
	// the number of mana type should remain stable
	for (i = 0; i < kManaNumManaTypes; i++) {
		manaAmount      = stats->mana(i);
		baseManaAmount  = baseStatsRef.mana(i);

		// check for new data
		if (manaAmount != _currentMana[i] || baseManaAmount != _currentBaseMana[i]) {
			return true;
		}
	}

	return false;
}


bool CManaIndicator::update(PlayerActor *player) {
	assert(player);

	// get the ability scores for this character
	ActorAttributes *stats          = player->getEffStats();
	ActorAttributes baseStatsRef    = player->getBaseStats();
	int16           manaAmount;
	int16           baseManaAmount;
	uint16          i;
	bool            newData = false;

	// this could do more array checking, but
	// the number of mana type should remain stable
	for (i = 0; i < kManaNumManaTypes; i++) {
		manaAmount      = stats->mana(i);
		baseManaAmount  = baseStatsRef.mana(i);

		// check for new data
		if (manaAmount != _currentMana[i] || baseManaAmount != _currentBaseMana[i]) {
			newData = true;

			_currentMana[i]        = manaAmount;
			_currentBaseMana[i]    = baseManaAmount;
		}

		// get manaLine info ( which star/ring image, and position on screen )
		// from getStarInfo which takes the mana type index ( i ),
		// current mana total, and the player base mana
		if (newData == true) {
			getManaLineInfo(i, manaAmount, baseManaAmount, &_manaLines[i]);
		}
	}

	// return the state of data change
	if (newData  == false) {
		return false;
	} else {
		return true;
	}
}

//  A generalized interpolation template
template<class T> inline T LERP(T p1, T p2, int32 steps, int32 stepNum) {
	return p1 + (((p2 - p1) * stepNum) / steps);
}

void CManaIndicator::getManaLineInfo(uint16 index,
                                     int16 manaAmount,
                                     int16 baseManaAmount,
                                     manaLineInfo *info) {
	Point16 basePos = Point16(kAreaXSize / 2, kAreaYSize / 2);

	// div zero prevention
	if (manaAmount == 0) manaAmount = 1;
	if (baseManaAmount == 0) baseManaAmount = 1;

	manaLineInfo manaInfo;

	//  Calculate the positions of the mana stars, and which images to use.
	manaInfo.starPos        = LERP(basePos,
	                               _starRingEndPos[index],
	                               (int32)kManaMaxLevel,
	                               (int32)manaAmount);

	manaInfo.ringPos        = LERP(basePos,
	                               _starRingEndPos[index],
	                               (int32)kManaMaxLevel,
	                               (int32)baseManaAmount);

	manaInfo.starImageIndex = clamp(0,     manaAmount * kResNumStars / kManaMaxLevel, kResNumStars - 1);
	manaInfo.ringImageIndex = clamp(0, baseManaAmount * kResNumStars / kManaMaxLevel, kResNumRings - 1);

	// now do centering correct for images
	manaInfo.starPos.x -= _starSizes[manaInfo.starImageIndex].x / 2;
	manaInfo.starPos.y -= _starSizes[manaInfo.starImageIndex].y / 2;
	manaInfo.ringPos.x -= _ringSizes[manaInfo.ringImageIndex].x / 2;
	manaInfo.ringPos.y -= _ringSizes[manaInfo.ringImageIndex].y / 2;

	// return the manaLineInfo struct info about mana star ring
	*info = manaInfo;
}

/* ===================================================================== *
    CHealthIndicator: Health star indicator
 * ===================================================================== */

// The compact HP control owns one hit/redraw rectangle for both original image layers.
class HealthImage : public GfxCompImage {
	void *_frame;
public:
	HealthImage(gPanelList &list, const Rect16 &box, void **images, void *frame,
	            int16 count, int16 initial, uint16 brother, AppFunc *cmd)
	    : GfxCompImage(list, box, images, count, initial, brother, cmd),
	      _frame(frame) {}
	void drawClipped(gPort &port, const Point16 &offset, const Rect16 &clip) override {
		if (!sidebarLayoutApplied) {
			GfxCompImage::drawClipped(port, offset, clip);
			return;
		}
		if (!_extent.overlap(clip)) return;
		SAVE_GPORT_STATE(port);
		byte full[33 * 33]{};
		gPixelMap image;
		image._size = Point16(33, 33);
		image._data = full;
		gPort temporary;
		temporary.setMap(&image);
		temporary.setMode(kDrawModeMatte);
		if (isGhosted()) drawCompressedImageGhosted(temporary, Point16(1, 1), getCurrentCompImage());
		else drawCompressedImage(temporary, Point16(1, 1), getCurrentCompImage());
		drawCompressedImage(temporary, Point16(0, 0), _frame);
		byte compact[28 * 27];
		for (int y = 0; y < 27; ++y)
			for (int x = 0; x < 28; ++x)
				compact[y * 28 + x] = full[(y * 33 / 27) * 33 + x * 33 / 28];
		image._size = Point16(28, 27);
		image._data = compact;
		port.setMode(kDrawModeMatte);
		port.bltPixels(image, 0, 0, _extent.x - offset.x, _extent.y - offset.y, 28, 27);
	}
};

CHealthIndicator::CHealthIndicator(AppFunc *cmd) {
	uint16 i;

	// init the resource handle with the image group context
	_healthRes = resFile->newContext(imageGroupID, "health imagery context");

	// load in health star imagery
	_starImag = loadButtonRes(_healthRes, kHealthStarStart, kHealthStarNum, 'S', 'T', 'A');

	// load in the health star border
	_starFrameImag    = g_vm->_imageCache->requestImage(_healthRes, MKTAG('B', 'T', 'N', kHealthStarFrameResNum));

	// set the image indexes to nominal startup values
	for (i = 0; i < kHealthNumControls + 1; i++) {
		_imageIndexMemory[i] = -1;
	}

	// setup the id's for each of the stars
	_starIDs[0] = kUiJulian;
	_starIDs[1] = kUiPhillip;
	_starIDs[2] = kUiKevin;


	// health controls for the trio view
	// deallocated with panel
	for (i = 0; i < kHealthNumControls; i++) {
		_starBtns[i] = new HealthImage(*trioControls,
		                           Rect16(kHealthStarXPos,
		                                  kHealthStarYPos + kHealthStarYOffset * i,
		                                  kHealthStarXSize,
		                                  kHealthStarYSize),
		                           _starImag,
		                           _starFrameImag,
		                           kHealthStarNum,
		                           kHealthStarInitial,
		                           _starIDs[i],
		                           cmd);


		// image control for the star border/frame trio mode
		_starFrames[i] = new GfxCompImage(*trioControls,
		                             Rect16(kHealthFrameXPos,
		                                    kHealthFrameYPos + kHealthStarYOffset * i,
		                                    kHealthFrameXSize,
		                                    kHealthFrameYSize),
		                             _starFrameImag,
		                             0,
		                             nullptr);


	}
	// health control for individual mode
	// deallocated with panel
	_indivStarBtn = new HealthImage(*indivControls,
	                          Rect16(kHealthStarXPos,
	                                 kHealthStarYPos,
	                                 kHealthStarXSize,
	                                 kHealthStarYSize),
	                          _starImag,
	                          _starFrameImag,
	                          kHealthStarNum,
	                          kHealthStarInitial,
	                          kUiIndiv,
	                          cmd);

	// image control for the star border/frame indiv mode
	_indivStarFrame = new GfxCompImage(*indivControls,
	                             Rect16(kHealthFrameXPos,
	                                    kHealthFrameYPos,
	                                    kHealthFrameXSize,
	                                    kHealthFrameYSize),
	                             _starFrameImag,
	                             0,
	                             nullptr);

	// release resource context
	if (_healthRes) {
		resFile->disposeContext(_healthRes);
		_healthRes = nullptr;
	}
}


void CHealthIndicator::layout(bool alternate) {
	const int x = Native::displayLayout().sidebarOffset;
	for (int i = 0; i < kHealthNumControls; ++i) {
		_starBtns[i]->setControlExtent(alternate ? Rect16(592 + x, 22 + 150 * i, 28, 27)
		    : Rect16(kHealthStarXPos + x, kHealthStarYPos + kHealthStarYOffset * i,
		             kHealthStarXSize, kHealthStarYSize));
		_starFrames[i]->enable(!alternate);
		_starFrames[i]->setControlExtent(Rect16(kHealthFrameXPos + x,
		    kHealthFrameYPos + kHealthStarYOffset * i, kHealthFrameXSize, kHealthFrameYSize));
	}
	_indivStarBtn->setControlExtent(alternate ? Rect16(592 + x, 22, 28, 27)
	    : Rect16(kHealthStarXPos + x, kHealthStarYPos, kHealthStarXSize, kHealthStarYSize));
	_indivStarFrame->enable(!alternate);
	_indivStarFrame->setControlExtent(Rect16(kHealthFrameXPos + x, kHealthFrameYPos,
	                                       kHealthFrameXSize, kHealthFrameYSize));
}

CHealthIndicator::~CHealthIndicator() {
	// release star imagery
	unloadImageRes(_starImag, kHealthStarNum);

	// release star frame imagery
	g_vm->_imageCache->releaseImage(_starFrameImag);
}

//  Recalculate and update the health star for a particular brother

void CHealthIndicator::updateStar(GfxCompImage *starCtl, int32 bro, int32 baseVitality, int32 curVitality) {
	assert(baseVitality >= 0);

	int16 maxStar, imageIndex;

	// prevent div zero
	if (baseVitality == 0) baseVitality = 1;

	maxStar = clamp(0, baseVitality / 10 + 14, kHealthStarLevels - 1);
//	imageIndex = (int16)( sqrt( sqrt( (double)curVitality ) ) * maxStar) / sqrt( sqrt( (double)baseVitality ) );
	imageIndex = (int16)(sqrt((double)MAX((int32)0, curVitality)) * maxStar) / sqrt((double)baseVitality);

	// prevent needless draws
	if (_imageIndexMemory[bro] != imageIndex) {
		starCtl->setCurrent(imageIndex);
		starCtl->invalidate();

		_imageIndexMemory[bro] = imageIndex;
	}
}

void CHealthIndicator::update() {
	if (g_vm->_indivControlsFlag) {
		// get the stats for the selected brother
		int16 baseVitality  = g_vm->_playerList[translatePanID(kUiIndiv)]->getBaseStats().vitality;
		int16 currVitality  = g_vm->_playerList[translatePanID(kUiIndiv)]->getEffStats()->vitality;

		updateStar(_indivStarBtn, kUiIndiv, baseVitality, currVitality);
	} else {

		for (uint16 i = 0; i < kHealthNumControls; i++) {
			// get the stats for the selected brother
			int16 baseVitality  = g_vm->_playerList[i]->getBaseStats().vitality;
			int16 currVitality  = g_vm->_playerList[i]->getEffStats()->vitality;

			updateStar(_starBtns[i], i, baseVitality, currVitality);
		}
	}
}
} // namespace Saga2
