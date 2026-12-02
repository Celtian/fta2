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
#include "saga2/objects.h"
#include "saga2/contain.h"
#include "saga2/grabinfo.h"
#include "saga2/motion.h"
#include "saga2/uimetrcs.h"
#include "saga2/localize.h"
#include "saga2/intrface.h"
#include "saga2/spellbuk.h"
#include "saga2/imagcach.h"
#include "saga2/hresmgr.h"
#include "saga2/fontlib.h"
#include "saga2/inventory_ui.h"
#include "saga2/gpointer.h"
#include "saga2/modal.h"

#include "saga2/pclass.r"

namespace Saga2 {
extern ReadyContainerView *TrioCviews[kNumViews];
extern ReadyContainerView *indivCviewTop, *indivCviewBot;
extern SpriteSet *objectSprites;
extern Alarm containerObjTextAlarm;
extern bool gameSetupComplete;
extern hResContext *containerRes;

static const ContainerAppearanceDef readyContainerAppearance = {
	{0, 0, 0, 0},
	{476, 105, 0, 0},
	{0, 0, 0, 0},
	{0, 0, 0, 0},
	{0, 0, 0, 0},
	{0, 0, 0, 0},
	{ 0, 0 },
	{ 0, 0 },
	{kIconOriginX - 1, kIconOriginY - 1 - 8},
	{kIconSpacingX, kIconSpacingY},
	1, 3,
	3
};

ContainerView::ContainerView(
    gPanelList      &list,
    const Rect16    &rect,
    ContainerNode   &nd,
    const ContainerAppearanceDef &app,
    AppFunc         *cmd)
	: gControl(list, rect, nullptr, 0, cmd),
	  _iconOrigin(app.iconOrigin),
	  _iconSpacing(app.iconSpacing),
	  _visibleRows(app.rows),
	  _visibleCols(app.cols),
	  _node(nd) {
	_containerObject = GameObject::objectAddress(nd._object);
	_scrollPosition  = 0;
	_totalRows       = app.totRows;
	setMousePoll(true);
	_totalMass = 0;
	_totalBulk = 0;
	_numObjects = 0;
}

//  Destructor
ContainerView::~ContainerView() {
	cancelSpellDrag();
}

//  returns true if the object is visible for this type of
//  container.
bool ContainerView::isVisible(GameObject *item) {
	ProtoObj *proto = item->proto();

	if (proto->containmentSet() & ProtoObj::kIsEnchantment)
		return false;

	//  If Intangible Container then don't show it.
	if ((proto->containmentSet() & (ProtoObj::kIsContainer | ProtoObj::kIsIntangible)) == (ProtoObj::kIsContainer | ProtoObj::kIsIntangible))
		return true;

	return true;
}

//  total the mass, bulk, and number of all objects in container.
void ContainerView::totalObjects() {
	ObjectID objID;
	GameObject *item = nullptr;

	_totalMass   = 0;
	_totalBulk   = 0;
	_numObjects  = 0;

	if (_containerObject == nullptr) return;

	RecursiveContainerIterator  iter(_containerObject);

	//  See if he has enough currency
	for (objID = iter.first(&item); objID != Nothing; objID = iter.next(&item)) {
		//  If the object is visible, then add to total mass and
		//  bulk.
		if (isVisible(item)) {
			uint16  numItems;

			ProtoObj *proto = item->proto();

			_numObjects++;

			// if it's mergeable calc using the getExtra method of
			// quantity calculation
			// if not, then use the objLoc.z method
			if (proto->flags & ResourceObjectPrototype::kObjPropMergeable)
				numItems = item->getExtra();
			else numItems = 1;

			_totalMass += proto->mass * numItems;
			_totalBulk += proto->bulk * numItems;
		}
	}
}

//  Return the Nth visible object from this container.
ObjectID ContainerView::getObject(int16 slotNum) {
	ObjectID        objID;
	GameObject      *item;

	if (_containerObject == nullptr) return Nothing;

	ContainerIterator   iter(_containerObject);

	//  Iterate through all the objects in the container.
	while ((objID = iter.next(&item)) != Nothing) {
		//  If the object is visible, then check which # it is,
		//  and return the object if slotnum has been decremented
		//  to zero.
		if (isVisible(item)) {
			if (slotNum == 0) return objID;
			slotNum--;
		}
	}
	return Nothing;
}

//  REM: We need to handle the case of a NULL container here...
//  Draw the contents of the container.
void ContainerView::drawEmptySlots(gPort &port, Point16 origin) {
	const int16 originX = origin.x, originY = origin.y;
	if (!supportsGridScrolling())
		return;
	// Use a clean stamp so quantity text styles cannot leak into placeholders.
	byte pixels[kIconWidth * kIconHeight]{};
	gPixelMap stamp;
	stamp._size = Point16(kIconWidth, kIconHeight);
	stamp._data = pixels;
	gPort stampPort;
	stampPort.setMap(&stamp);
	stampPort.setFont(&ThinFix8Font);
	stampPort.setColor(37);
	stampPort.setOutlineColor(24);
	stampPort.setStyle(kTextStyleOutline);
	SAVE_GPORT_STATE(port);
	port.setMode(kDrawModeMatte);
	for (int row = _scrollPosition; row < MIN(_totalRows, _scrollPosition + _visibleRows); ++row) {
		for (int column = 0; column < _visibleCols; ++column) {
			if (getObject(TilePoint(row, column, 1)))
				continue;
			memset(pixels, 0, sizeof(pixels));
			char number[12];
			Native::sprintf_s(number, "%d", InventoryUI::slotNumber(row, column, _visibleCols));
			stampPort.moveTo(
			    (kIconWidth - TextWidth(&ThinFix8Font, number, -1, kTextStyleOutline)) / 2,
			    (kIconHeight - ThinFix8Font.height) / 2);
			stampPort.drawText(number);
			port.bltPixels(stamp, 0, 0, originX + column * (_iconSpacing.x + kIconWidth),
			               originY + (row - _scrollPosition) * (_iconSpacing.y + kIconHeight),
			               kIconWidth, kIconHeight);
		}
	}
}

void ContainerView::drawClipped(
    gPort           &port,
    const Point16   &offset,
    const Rect16    &r) {
	//  Coordinates to draw the inventory icon at.
	int16           x,
	                y;

	//  Coordinates for slot 0,0.
	int16           originX = _extent.x - offset.x + _iconOrigin.x,
	                originY = _extent.y - offset.y + _iconOrigin.y;

	ObjectID        objID;
	GameObject      *item;

	//  Iterator class for the container.
	ContainerIterator   iter(_containerObject);

	//  Color set to draw the object.
	ColorTable      objColors;

	//  If there's no overlap between extent and clip, then return.
	if (!_extent.overlap(r)) return;

	drawEmptySlots(port, Point16(originX, originY));

	//  Iterate through each item within the container.
	while ((objID = iter.next(&item)) != Nothing) {
		TilePoint   objLoc;
		ProtoObj    *objProto = item->proto();

		objLoc = item->getLocation();

		if (objLoc.z == 0) continue;

		//  Draw object only if visible and in a visible row & col.
		if (objLoc.u < _scrollPosition || objLoc.u >= _scrollPosition + _visibleRows)
			continue;
		if (objLoc.v >= _visibleCols || !isVisible(item))
			continue;
		Sprite *spr;
		ProtoObj *proto = item->proto();
		Point16 sprPos;

		y = originY + (objLoc.u - _scrollPosition) * (_iconSpacing.y + kIconHeight);
		x = originX + objLoc.v * (_iconSpacing.x + kIconWidth);

		//  Get the address of the sprite.
		spr = proto->getSprite(item, ProtoObj::kObjInContainerView).sp;

		sprPos.x = x + ((kIconWidth - spr->size.x) >> 1) - spr->offset.x;
		sprPos.y = y + ((kIconHeight - spr->size.y) >> 1) - spr->offset.y;

		//  Build the color table.
		item->getColorTranslation(objColors);
		//  Draw the sprite into the port

		DrawColorMappedSprite(port, sprPos, spr, objColors);

		// check to see if selecting amount for this objec
		if (g_vm->_cnm->_objToGet == item) {
			Point16 selectorPos = Point16(x + ((kIconWidth - kSelectorX) >> 1),
			                              y + ((kIconHeight - kSelectorY) >> 1));

			// draw the selector thingy
			drawSelector(port, selectorPos);

			// set the position of the inc center
			g_vm->_cnm->_amountIndY = y - (kSelectorY >> 1) - 12;
		} else
			drawQuantity(port, item, objProto, x, y);
	}
}

bool ContainerView::supportsGridScrolling() const {
	return _node.getType() == ContainerNode::kPhysicalType ||
	       _node.getType() == ContainerNode::kMentalType;
}

void ContainerView::handleWheel(Point16 position, float delta) {
	if (!supportsGridScrolling()) return;
	const int next = InventoryUI::scrollRows(_scrollPosition, _visibleRows, _totalRows,
	                                       delta, _wheelRemainder);
	if (next == _scrollPosition) return;
	_scrollPosition = next;
	_window.update(_extent);
	updateMouseText(position);
}

// draws the mereged object multi-item selector
void ContainerView::drawSelector(gPort &port, Point16 &pos) {
	char buf[20];
	uint8   num;

	SAVE_GPORT_STATE(port);

	// draw the arrow images
	drawCompressedImage(port, pos, g_vm->_cnm->_selImage);

	// draw the number of items selected thus far
	num = Native::sprintf_s(buf, " %d ", g_vm->_cnm->_numPicked);

	port.moveTo(Point16(pos.x - ((3 * (num - 3)) + 1),  pos.y + 7));
	port.setFont(&Helv11Font);
	port.setColor(11);                   // set color to white
	port.setStyle(kTextStyleThickOutline);
	port.setOutlineColor(24);                // set outline color to black
	port.setMode(kDrawModeMatte);

	port.drawText(buf);
}

void ContainerView::drawQuantity(
    gPort           &port,
    GameObject      *item,
    ProtoObj        *objProto,
    int16           x,
    int16           y) {
	int16       quantity;

	quantity = (objProto->flags & ResourceObjectPrototype::kObjPropMergeable)
	           ? item->getExtra()
	           : item->getLocation().z;

	if (quantity > 1) {
		SAVE_GPORT_STATE(port);
		char buf[8];

		// draw the number of items selected thus far
		Native::sprintf_s(buf, "%d", quantity);

		port.moveTo(x - 1,  y + 22);
		port.setFont(&Helv11Font);
		port.setColor(11);                   // set color to white
		port.setStyle(kTextStyleThickOutline);
		port.setOutlineColor(24);                // set outline color to black
		port.setMode(kDrawModeMatte);

		port.drawText(buf);
	}
}

void ContainerView::setContainer(GameObject *containerObj) {
	if (_containerObject != containerObj) cancelSpellDrag();
	const bool changedCategory = _node.getType() == ContainerNode::kMentalType &&
	                             _containerObject != containerObj;
	_containerObject = containerObj;
	totalObjects();
	if (changedCategory) {
		_scrollPosition = 0;
		_wheelRemainder = 0;
		if (g_vm->_toolBase->isMousePanel(this)) {
			Point16 position, offset;
			g_vm->_pointer->getImageCurPos(position);
			g_vm->_pointer->getImage(offset);
			const auto box = _window.getExtent();
			position = position - offset - Point16(box.x + _extent.x, box.y + _extent.y);
			updateMouseText(position);
		}
	}
}


//	Get the slot that the point is over
TilePoint ContainerView::pickObjectSlot(const Point16 &pickPos) {
	TilePoint   slot;
	Point16     temp;

	//  Compute the u/v of the slot that they clicked on.
	temp   = pickPos + _iconSpacing / 2 - _iconOrigin;
	slot.v = clamp(0, temp.x / (kIconWidth  + _iconSpacing.x), _visibleCols - 1);
	slot.u = clamp(0, temp.y / (kIconHeight + _iconSpacing.y), _visibleRows - 1) + _scrollPosition;
	slot.z = 1;
	return slot;
}

//	Get the object that the pointer is over
GameObject *ContainerView::getObject(const TilePoint &slot) {
	GameObject *item;
	TilePoint   loc;

	item = _containerObject->child();

	while (item != nullptr) {
		//  Skip objects that are stacked behind other objects
		if (item->getLocation().z != 0) {
			ProtoObj *proto = item->proto();

			loc = item->getLocation();

			if (
			    (loc.u == slot.u) &&
			    (loc.v == slot.v) &&
			    //Skip The Enchantments
			    (!(proto->containmentSet() & ProtoObj::kIsEnchantment))
			) {
				return item;
			}
		}

		item = item->next();
	}

	return nullptr;

}

//	Get the object ID that the point is over
ObjectID ContainerView::pickObjectID(const Point16 &pickPos) {
	TilePoint       slot;
	GameObject      *item;

	slot = pickObjectSlot(pickPos);
	item = getObject(slot);

	if (item != nullptr) {
		return item->thisID();
	} else {
		return 0;
	}
}

//	Get the object ID that the point is over
GameObject *ContainerView::pickObject(const Point16 &pickPos) {
	TilePoint       slot;
	GameObject      *item;

	slot = pickObjectSlot(pickPos);
	item = getObject(slot);

	return item;
}

bool ContainerView::activate(gEventType why) {
	gPanel::activate(why);

	return true;
}

void ContainerView::deactivate() {
	cancelSpellDrag();
	gPanel::deactivate();
}

void ContainerView::updateMouseText(Point16 &pickPos) {
	ObjectID slotID = pickObjectID(pickPos);

	// set the mouse text to null if there is no object to get hints about
	if (slotID == Nothing) {
		// clear out the mouse text
		g_vm->_mouseInfo->setText(nullptr);
		g_vm->_cnm->_mouseText[0] = 0;

		// reset the last picked thingy
		g_vm->_cnm->_lastPickedObjectID          = Nothing;
		g_vm->_cnm->_lastPickedObjectQuantity    = -1;

		// set the display alarm to false
		g_vm->_cnm->_objTextAlarm = false;

		return;
	}

	// get handles to the object in question
	GameObject  *slotObject = GameObject::objectAddress(slotID);

	if (slotID == g_vm->_cnm->_lastPickedObjectID && slotObject->getExtra() == g_vm->_cnm->_lastPickedObjectQuantity) {
		return; // same object, bug out
	} else {
		// was not same, but is now.
		g_vm->_cnm->_lastPickedObjectID          = slotID;
		g_vm->_cnm->_lastPickedObjectQuantity    = slotObject->getExtra();

		// clear out the mouse text
		g_vm->_mouseInfo->setText(nullptr);
		g_vm->_cnm->_mouseText[0] = 0;

		// reset the alarm flag
		g_vm->_cnm->_objTextAlarm = false;

		// set the hint alarm
		containerObjTextAlarm.set(kTicksPerSecond / 2);

		// put the normalized text into mouseText
		slotObject->objCursorText(g_vm->_cnm->_mouseText, ContainerManager::kBufSize);
	}
}

/* ===================================================================== *
    EnchantmentContainerView member functions
 * ===================================================================== */

EnchantmentContainerView::EnchantmentContainerView(
    gPanelList      &list,
    ContainerNode   &nd,
    const ContainerAppearanceDef &app,
    AppFunc         *cmd)
	: ContainerView(list, app.viewRect, nd, app, cmd) {
}

//  Check If Sprite Should Be Shown
bool EnchantmentContainerView::pointerHit(gPanelMessage &) {
	return true;
}

void EnchantmentContainerView::pointerMove(gPanelMessage &) {}

/* ===================================================================== *
    ReadyContainerView member functions
 * ===================================================================== */

ReadyContainerView::ReadyContainerView(
    gPanelList      &list,
    const Rect16    &box,
    ContainerNode   &nd,
    void            **backgrounds,
    int16           numRes,
    int16           numRows,
    int16           numCols,
    int16           totRows,
    AppFunc         *cmd)
	: ContainerView(list, box, nd, readyContainerAppearance, cmd) {
	//  Over-ride row and column info in appearance record.
	_visibleRows = numRows;
	_visibleCols = numCols;
	_totalRows   = totRows;

	if (backgrounds) {
		_backImages  = backgrounds;
		_numIm       = numRes;
	} else {
		_backImages  = nullptr;
		_numIm       = 0;
	}
}

void ReadyContainerView::setScrollOffset(int8 num) {
	if (num > 0) {
		_scrollPosition = num;
	}
}

void ReadyContainerView::timerTick(gPanelMessage &msg) {
	// validate objToGet and make sure that the number selected for move
	// is less than or equal to the number of items present in the merged object
	if (g_vm->_cnm->_objToGet && g_vm->_cnm->_amountIndY != -1) {
		ContainerView::timerTick(msg);

		// redraw the container to draw the amount indicator
		draw();
	}
}

void ReadyContainerView::drawSlotImage(gPort &port, const Point16 &pos, int16 index) {
	if (isGhosted())
		drawCompressedImageGhosted(port, pos, _backImages[index % _numIm]);
	else
		drawCompressedImage(port, pos, _backImages[index % _numIm]);
}

void ReadyContainerView::drawSlotBackgrounds(gPort &port, const Point16 &offset) {
	int16 x, y, col, row;
	int16 originX = _extent.x - offset.x + _iconOrigin.x;
	int16 originY = _extent.y - offset.y + _iconOrigin.y;
	//  Draw the boxes for visible rows and cols.

	if (_backImages) {
		int16   i;
		Point16 drawOrg(_extent.x - offset.x + kBackOriginX,
		                _extent.y - offset.y + kBackOriginY);

		for (y = drawOrg.y, row = 0;
		        row < _visibleRows;
		        row++, y += _iconSpacing.y + kIconHeight) {
			// reset y for background image stuff
			//y = drawOrg.y;

			for (i = 0, x = drawOrg.x, col = 0;
			        col < _visibleCols;
			        i++, col++, x += _iconSpacing.x + kIconWidth) {
				Point16 pos(x, y);

				drawSlotImage(port, pos, i);
			}

		}
		return;
	}
	for (y = originY, row = 0; row < _visibleRows; row++, y += _iconSpacing.y + kIconHeight) {

		for (x = originX, col = 0; col < _visibleCols; col++, x += _iconSpacing.x + kIconWidth) {
			//  REM: We need to come up with some way of
			//  indicating how to render the pattern data which
			//  is behind the object...
			port.setColor(14);
			port.fillRect(x, y, kIconWidth, kIconHeight);
		}
	}
}

void ReadyContainerView::drawReadyItem(gPort &port, GameObject *item, const Point16 &slot,
									   const Point16 &sprPos, Sprite *spr) {
	int16 x = slot.x, y = slot.y;
	ProtoObj *proto = item->proto();
	ColorTable objColors;
	//  Draw the "in use" indicator.
	if (_backImages && proto->isObjectBeingUsed(item)) {
		drawCompressedImage(port, Point16(x - 4, y - 4), _backImages[3]);
	}

	//  Build the color table.
	item->getColorTranslation(objColors);

	//  Draw the sprite into the port
	DrawColorMappedSprite(port, sprPos, spr, objColors);

	// check to see if selecting amount for this objec
	if (g_vm->_cnm->_objToGet == item) {
		Point16 selectorPos =
			Point16(x + ((kIconWidth - kSelectorX) >> 1), y + ((kIconHeight - kSelectorY) >> 1));

		// draw the selector thingy
		drawSelector(port, selectorPos);

		// set the position of the inc center
		g_vm->_cnm->_amountIndY = y - (kSelectorY >> 1) + 28; // extent.y;
	} else
		drawQuantity(port, item, proto, x, y);
}

void ReadyContainerView::drawClipped(
    gPort           &port,
    const Point16   &offset,
    const Rect16    &r) {
	//  Coordinates to draw the inventory icon at.
	int16           x,
	                y;

	//  Coordinates for slot 0,0.
	int16           originX = _extent.x - offset.x + _iconOrigin.x,
	                originY = _extent.y - offset.y + _iconOrigin.y;


	ObjectID        objID;
	GameObject      *item;

	//  Iterator class for the container.
	ContainerIterator   iter(_containerObject);


	//  If there's no overlap between extent and clip, then return.
	if (!_extent.overlap(r)) return;

	drawSlotBackgrounds(port, offset);

	//  Iterate through each item within the container.
	while ((objID = iter.next(&item)) != Nothing) {

		TilePoint   objLoc;
		ProtoObj    *objProto = item->proto();

		//  If Intangible Container then don't show it.
		if ((objProto->containmentSet() & (ProtoObj::kIsContainer | ProtoObj::kIsIntangible)) == (ProtoObj::kIsContainer | ProtoObj::kIsIntangible))
			continue;

		objLoc = item->getLocation();

		if (objLoc.z == 0) continue;

		//  Draw object only if visible and in a visible row & col.
		if (objLoc.u < _scrollPosition || objLoc.u >= _scrollPosition + _visibleRows)
			continue;
		if (objLoc.v >= _visibleCols || !isVisible(item))
			continue;
		Sprite *spr;
		ProtoObj *proto = item->proto();
		Point16 sprPos;

		y = originY + (objLoc.u - _scrollPosition) * (_iconSpacing.y + kIconHeight);
		x = originX + objLoc.v * (_iconSpacing.x + kIconWidth);

		//  Get the address of the sprite.
		spr = proto->getSprite(item, ProtoObj::kObjInContainerView).sp;

		sprPos.x = x + ((kIconWidth - spr->size.x) >> 1) - spr->offset.x;
		sprPos.y = y + ((kIconHeight - spr->size.y) >> 1) - spr->offset.y;

		if (isGhosted())
			return;

		drawReadyItem(port, item, Point16(x, y), sprPos, spr);
	}
}

} // namespace Saga2
