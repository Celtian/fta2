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

bool ContainerView::validSpellDrag() const {
	if (_spellDragObject == Nothing || _node.getType() != ContainerNode::kMentalType ||
	    _node._mindType != 1 || !_containerObject ||
	    _containerObject->thisID() != _spellDragContainer) return false;
	const auto object = GameObject::objectAddress(_spellDragObject);
	return object->IDParent() == _spellDragContainer &&
	       _containerObject->possessor() == _node.getObject() &&
	       (object->containmentSet() & (ProtoObj::kIsSpell | ProtoObj::kIsSkill)) &&
	       !object->isTrueSkill() &&
	       object->getLocation() == _spellDragSlot &&
	       g_vm->_mouseInfo->getObjectId() == _spellDragObject;
}

void ContainerView::cancelSpellDrag() {
	const auto object = _spellDragObject;
	_spellDragObject = _spellDragContainer = Nothing;
	_spellDragging = false;
	if (object != Nothing) _wheelRemainder = 0;
	if (object != Nothing && g_vm->_mouseInfo &&
	    g_vm->_mouseInfo->getObjectId() == object) {
		g_vm->_mouseInfo->replaceObject();
		g_vm->_cnm->_lastPickedObjectID = Nothing;
		g_vm->_cnm->_lastPickedObjectQuantity = -1;
		g_vm->_cnm->_mouseText[0] = 0;
		g_vm->_mouseInfo->setText(nullptr);
	}
}

bool ContainerView::gridDropInside(Point16 position) const {
	if (ModalWindow::_current || position.x < 0 || position.y < 0 ||
	    position.x >= _extent.width || position.y >= _extent.height) return false;
	const auto box = _window.getExtent();
	const auto absolute = position + Point16(box.x + _extent.x, box.y + _extent.y);
	gWindow *front = nullptr;
	for (auto it = g_vm->_toolBase->bottomWindowIterator();
	     it != g_vm->_toolBase->topWindowIterator(); ++it)
		if ((*it)->getExtent().ptInside(absolute)) front = *it;
	return front == &_window;
}

void ContainerView::pointerDrag(gPanelMessage &msg) {
	if (_spellDragObject == Nothing || !msg._leftButton) return;
	if (!validSpellDrag() || msg._rightButton || ModalWindow::_current) {
		cancelSpellDrag();
		return;
	}
	if (std::abs(int(msg._pickPos.x) - _spellDragStart.x) >= 4 ||
	    std::abs(int(msg._pickPos.y) - _spellDragStart.y) >= 4)
		_spellDragging = true;
}

void ContainerView::pointerMove(gPanelMessage &msg) {
	if (msg._pointerLeave) {
		_wheelRemainder = 0;
		g_vm->_cnm->_lastPickedObjectID = Nothing;
		g_vm->_cnm->_lastPickedObjectQuantity = -1;
		g_vm->_mouseInfo->setText(nullptr);
		g_vm->_cnm->_mouseText[0] = 0;

		// static bool that tells if the mouse cursor
		// is in a panel
		g_vm->_cnm->_mouseInView = false;
		g_vm->_mouseInfo->setDoable(true);
	} else {
//		if( msg.pointerEnter )
		{
			// static bool that tells if the mouse cursor
			// is in a panel
			g_vm->_cnm->_mouseInView = true;

			GameObject *mouseObject;
			mouseObject = g_vm->_mouseInfo->getObject();

			if (!_node.isAccessable(getCenterActorID())) {
				g_vm->_mouseInfo->setDoable(false);
			} else if (mouseObject == nullptr) {
				g_vm->_mouseInfo->setDoable(true);
			} else {
				g_vm->_mouseInfo->setDoable(_containerObject->canContain(mouseObject->thisID()));
			}
		}

		//  Determine if mouse is pointing at a new object
		updateMouseText(msg._pickPos);
	}
}

void ContainerView::dispatchHeldObject(gPanelMessage &msg, GameObject *mouseObject,
                                       GameObject *slotObject) {
	const auto mouseSet = mouseObject->containmentSet();
	if (g_vm->_mouseInfo->getIntent() == GrabInfo::kIntDrop) {
		if (mouseSet & ProtoObj::kIsTangible) {
			dropPhysical(msg, mouseObject, slotObject, g_vm->_mouseInfo->getMoveCount());
		}

		//  intangibles are used by dropping them
		else if (mouseSet & (ProtoObj::kIsConcept | ProtoObj::kIsPsych | ProtoObj::kIsSpell |
							 ProtoObj::kIsSkill)) {
			useConcept(msg, mouseObject, slotObject);
		} else {
			// !!!! bad state, reset cursor
			g_vm->_mouseInfo->replaceObject();
		}
	} else if (g_vm->_mouseInfo->getIntent() == GrabInfo::kIntUse) {
		if (mouseSet & ProtoObj::kIsTangible) {
			usePhysical(msg, mouseObject, slotObject);
		} else if ((mouseSet & ProtoObj::kIsSpell) || (mouseSet & ProtoObj::kIsSkill)) {
			g_vm->_mouseInfo->replaceObject();
		} else {
			useConcept(msg, mouseObject, slotObject);
		}
	} else {
		// !!!! bad state, reset cursor
		g_vm->_mouseInfo->replaceObject();
	}
}

bool ContainerView::pointerHit(gPanelMessage &msg) {
	GameObject  *mouseObject;
	GameObject  *slotObject;

	slotObject  = pickObject(msg._pickPos);
	mouseObject = g_vm->_mouseInfo->getObject();

	if (!g_vm->_mouseInfo->getDoable()) return false;
	const bool reorderCandidate = _node.getType() == ContainerNode::kMentalType &&
	                              _node._mindType == 1 && slotObject && !mouseObject &&
	                              msg._leftButton && !msg._rightButton && !msg._doubleClick &&
	                              (slotObject->containmentSet() & (ProtoObj::kIsSpell | ProtoObj::kIsSkill)) &&
	                              !slotObject->isTrueSkill();

	if (msg._doubleClick && !g_vm->_cnm->_alreadyDone) {
		dblClick(mouseObject, slotObject, msg);
	} else if (mouseObject != nullptr) {
		g_vm->_cnm->_alreadyDone = true; // if object then no doubleClick

		dispatchHeldObject(msg, mouseObject, slotObject);
	} else {
		// default to doubleClick active
		g_vm->_cnm->_alreadyDone = false;
		// Preview a reorder without running the original take scripts. A plain
		// click runs that action on release once it is known not to be a drag.
		if (reorderCandidate)
			g_vm->_mouseInfo->copyObject(slotObject);
		else
			clickOn(msg, mouseObject, slotObject);
	}

	// total the mass and bulk of all the objects in this container
	totalObjects();
	_window.update(_extent);
	if (reorderCandidate && g_vm->_mouseInfo->getObject() == slotObject) {
		_spellDragObject = slotObject->thisID();
		_spellDragContainer = _containerObject->thisID();
		_spellDragSlot = slotObject->getLocation();
		_spellDragStart = msg._pickPos;
	}

	return activate(kEventMouseDown);
}

void ContainerView::reorderSpellAt(Point16 position) {

	const auto target = pickObjectSlot(position);
	auto source = GameObject::objectAddress(_spellDragObject);
	auto other = getObject(target);
	// Only slot coordinates change: no aliases, insertion scripts or spell actions.
	if (other != source) {
		if (other) {
			auto location = other->getLocation();
			location.u = _spellDragSlot.u;
			location.v = _spellDragSlot.v;
			other->setLocation(location);
		}
		auto location = source->getLocation();
		location.u = target.u;
		location.v = target.v;
		source->setLocation(location);
	}
}

void ContainerView::pointerRelease(gPanelMessage &msg) {
	if (_spellDragging) {
		if (validSpellDrag() && gridDropInside(msg._pickPos)) {
			reorderSpellAt(msg._pickPos);
		}
		cancelSpellDrag();
		_wheelRemainder = 0;
		g_vm->_cnm->_alreadyDone = true;
		_window.update(_extent);
		if (gridDropInside(msg._pickPos)) updateMouseText(msg._pickPos);
	} else {
		// A press/release without a drag retains the original click-to-use cursor.
		auto object = validSpellDrag() ? GameObject::objectAddress(_spellDragObject) : nullptr;
		cancelSpellDrag();
		if (object) clickOn(msg, nullptr, object);
	}
	// see if in multi-item get mode
	if (g_vm->_cnm->_objToGet) {
		g_vm->_cnm->_objToGet->take(getCenterActorID(), g_vm->_cnm->_numPicked);

		// reset the flags and pointer dealing with merged object movement
		g_vm->_cnm->_objToGet = nullptr;
		g_vm->_cnm->_numPicked = 1;
		g_vm->_cnm->_amountIndY = -1;
	}

	gPanel::deactivate();
}

void ContainerView::timerTick(gPanelMessage &msg) {
	// validate objToGet and make sure that the number selected for move
	// is less than or equal to the number of items present in the merged object
	if (g_vm->_cnm->_objToGet && g_vm->_cnm->_amountIndY != -1) {
		int32   rate = (g_vm->_cnm->_amountIndY - msg._pickAbsPos.y);

		rate = rate * ((rate > 0) ? rate : -rate);

		//  Add to the amount accumulator based on the mouse position
		g_vm->_cnm->_amountAccumulator += rate / 4;

		//  Take the top bits of the amount accumulator and add to
		//  the mergeable amount.
		g_vm->_cnm->_numPicked = clamp(1,
		                  g_vm->_cnm->_numPicked + (g_vm->_cnm->_amountAccumulator >> 8),
		                  g_vm->_cnm->_objToGet->getExtra());

		//  Now remove the bits that we added to the grab amount
		//  keep the remaining bits to accumulate for next time
		g_vm->_cnm->_amountAccumulator &= 0x00ff;
	}
}

void ContainerView::dblClick(GameObject *mouseObject, GameObject *slotObject, gPanelMessage &msg) {
	g_vm->_cnm->_alreadyDone = true;

	// double click stuff
	dblClickOn(msg, mouseObject, slotObject);
}

// activate the click function
void ContainerView::clickOn(
    gPanelMessage &,
    GameObject *,
    GameObject *cObj) {
	if (cObj != nullptr) {
		if (cObj->proto()->flags & ResourceObjectPrototype::kObjPropMergeable) {
			if (!rightButtonState()) {
				//  just get the object into the cursor
				cObj->take(getCenterActorID(), cObj->getExtra());
			} else {
				// activate multi-object get interface if a mergeable object
				getMerged(cObj);
				g_vm->_mouseInfo->setText(nullptr);
				g_vm->_cnm->_mouseText[0] = 0;
			}
		} else {
			//  just get the object into the cursor
			cObj->take(getCenterActorID(), g_vm->_cnm->_numPicked);
		}
	}
}

void ContainerView::getMerged(GameObject *obj) {
	// reset the number picked.
	g_vm->_cnm->_numPicked = 1;

	// set the object to be gotten
	g_vm->_cnm->_objToGet = obj;
}

// Activate the double click function
void ContainerView::dblClickOn(
    gPanelMessage &,
    GameObject *mObj,
    GameObject *) {
	if (mObj != nullptr) {
		ObjectID        possessor = mObj->possessor();
		ProtoObj        *proto = mObj->proto();
		PlayerActorID   pID;

		//  Only player actors can be possessors as far as the UI is concerned
		if (actorIDToPlayerID(possessor, pID) == false) possessor = Nothing;

		g_vm->_mouseInfo->replaceObject(); //Put Object Back
		if (!(proto->setUseCursor(mObj->thisID()))) {
			MotionTask::useObject(
			    possessor == Nothing ? *getCenterActor() : * (Actor *)GameObject::objectAddress(possessor),
			    *mObj);
		}
	}
}

// Validate the picked quantity independently from slot geometry.
static bool isWholeSwapSource(GameObject *source, int16 count) {
	return source->isMergeable() ? count == source->getExtra() : count == 1;
}

static bool isSwapTarget(GameObject *source, GameObject *target) {
	if (target->containmentSet() & ProtoObj::kIsContainer)
		return false;
	return GameObject::canStackOrMerge(source, target) == kCannotStackOrMerge;
}

struct PhysicalSwap {
	GameObject *source, *target;
	TilePoint from, to;
};

// Collect the complete destination stack before changing either slot.
static bool collectSwapStack(GameObject *container, const PhysicalSwap &swap,
                             Native::Array<GameObject *> &destination) {
	ContainerIterator children(container);
	GameObject *item;
	while (children.next(&item) != Nothing) {
		if (item == swap.source || (item->containmentSet() & ProtoObj::kIsEnchantment))
			continue;
		const auto slot = item->getLocation();
		if (slot.u == swap.from.u && slot.v == swap.from.v)
			return false;
		if (slot.u != swap.to.u || slot.v != swap.to.v)
			continue;
		if (item->proto() != swap.target->proto())
			return false;
		if (item != swap.target && slot.z != 0)
			return false;
		destination.push_back(item);
	}
	return !destination.empty() && swap.target->getLocation().z == int(destination.size());
}

// Reordering is local to one physical container; normal drop actions retain priority.
bool ContainerView::validPhysicalSwap(GameObject *source, GameObject *target, TilePoint slot,
									  int16 count) {
	if (!target || target == source || target->parent() != _containerObject)
		return false;
	if (source->isMoving() || target->isMoving())
		return false;
	if (getObject(slot) != target || !isSwapTarget(source, target))
		return false;
	if (!isWholeSwapSource(source, count))
		return false;
	return true;
}

bool ContainerView::trySwapPhysical(Point16 position, GameObject *source, GameObject *target, int16 count) {
	if (_node.getType() != ContainerNode::kPhysicalType ||
	    !_node.isAccessable(getCenterActorID()) || !gridDropInside(position) ||
	    source->parent() != _containerObject) return false;
	const auto from = source->getLocation();
	const auto to = pickObjectSlot(position);
	if (from.u < 0 || from.u >= _totalRows || from.v < 0 || from.v >= _visibleCols)
		return false;
	if (from.u == to.u && from.v == to.v) return true;
	if (!validPhysicalSwap(source, target, to, count))
		return false;

	// A picked item may leave a stack behind. Never overwrite that source slot.
	Native::Array<GameObject *> destination;
	if (!collectSwapStack(_containerObject, {source, target, from, to}, destination))
		return false;
	for (auto member : destination) {
		auto slot = member->getLocation();
		slot.u = from.u;
		slot.v = from.v;
		member->setLocation(slot);
	}
	auto slot = from;
	slot.u = to.u;
	slot.v = to.v;
	source->setLocation(slot);
	source->updateImage(_containerObject->thisID());
	g_vm->_cnm->_lastPickedObjectID = Nothing;
	g_vm->_cnm->_lastPickedObjectQuantity = -1;
	updateMouseText(position);
	return true;
}

// drop a physical object
void ContainerView::dropPhysical(
    gPanelMessage   &msg,
    GameObject      *mObj,
    GameObject      *cObj,
    int16           num) {
	assert(g_vm->_mouseInfo->getObject() == mObj);
	assert(mObj->containmentSet() & ProtoObj::kIsTangible);

	//  Place object back where it came from, temporarily
	g_vm->_mouseInfo->replaceObject();

	//  test to check if item is accepted by container
	if (_containerObject->canContain(mObj->thisID())) {
		if (trySwapPhysical(msg._pickPos, mObj, cObj, num)) {
			g_vm->_cnm->_alreadyDone = true;
			return;
		}
		Actor       *centerActor = getCenterActor();
		Location    loc(pickObjectSlot(msg._pickPos),
		                _containerObject->thisID());

		//  check if no object in the current slot
		if (cObj == nullptr) {
			MotionTask::dropObject(*centerActor, *mObj, loc, num);

			WriteStatusF(6, "No object state");
		} else {
			//  Try dropping this object on the object in the container
			MotionTask::dropObjectOnObject(*centerActor, *mObj, *cObj, num);
		}

		g_vm->_cnm->_alreadyDone = true;
	}
}

// use a physical object
void ContainerView::usePhysical(
    gPanelMessage   &msg,
    GameObject      *mObj,
    GameObject      *cObj) {
	assert(g_vm->_mouseInfo->getObject() == mObj);
	assert(mObj->containmentSet() & ProtoObj::kIsTangible);

	if (cObj == nullptr) {
		dropPhysical(msg, mObj, cObj);
	} else {
		g_vm->_mouseInfo->replaceObject();
		//  Use mouse object on container object
		MotionTask::useObjectOnObject(*getCenterActor(), *mObj, *cObj);
	}
}

// Use Concept or Psycological state
void ContainerView::useConcept(
    gPanelMessage   &msg,
    GameObject      *mObj,
    GameObject      *cObj) {
	assert(g_vm->_mouseInfo->getObject() == mObj);
	assert(mObj->containmentSet() & ProtoObj::kIsIntangible);

	g_vm->_mouseInfo->replaceObject();

	//  Determine if this object can go into this container
	if (_containerObject->canContain(mObj->thisID())) {
		ObjectID    centerActorID = getCenterActorID();

		if (cObj == nullptr) {
			//  If there is no object already in this slot drop the
			//  mouse object here

			Location    loc(pickObjectSlot(msg._pickPos),
			                _containerObject->thisID());

			mObj->drop(centerActorID, loc);
		} else
			//  If there is an object here drop the mouse object onto it
			mObj->dropOn(centerActorID, cObj->thisID());

		g_vm->_cnm->_alreadyDone = true;
	}
}

// Use Spell or Skill
void ContainerView::useSpell(
    gPanelMessage   &msg,
    GameObject      *mObj,
    GameObject      *cObj) {
	useConcept(msg, mObj, cObj);
}

//  Determine if the mouse is pointing at a new object, and if so,
//  adjust the mouse text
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
