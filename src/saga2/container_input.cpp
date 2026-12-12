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

static bool isReorderableSpell(GameObject *object) {
	return (object->containmentSet() & (ProtoObj::kIsSpell | ProtoObj::kIsSkill)) &&
		   !object->isTrueSkill();
}

static bool matchesSpellDrag(GameObject *object, ObjectID container, const TilePoint &slot) {
	return object->IDParent() == container && isReorderableSpell(object) &&
		   object->getLocation() == slot;
}

bool ContainerView::validSpellDrag() const {
	if (_spellDragObject == Nothing || _node.getType() != ContainerNode::kMentalType ||
		_node._mindType != 1 || !_containerObject ||
		_containerObject->thisID() != _spellDragContainer)
		return false;
	const auto object = GameObject::objectAddress(_spellDragObject);
	return _containerObject->possessor() == _node.getObject() &&
		   matchesSpellDrag(object, _spellDragContainer, _spellDragSlot) &&
		   g_vm->_mouseInfo->getObjectId() == _spellDragObject;
}

void ContainerView::cancelSpellDrag() {
	const auto object = _spellDragObject;
	_spellDragObject = _spellDragContainer = Nothing;
	_spellDragging = false;
	if (object != Nothing)
		_wheelRemainder = 0;
	if (object != Nothing && g_vm->_mouseInfo && g_vm->_mouseInfo->getObjectId() == object) {
		g_vm->_mouseInfo->replaceObject();
		g_vm->_cnm->_lastPickedObjectID = Nothing;
		g_vm->_cnm->_lastPickedObjectQuantity = -1;
		g_vm->_cnm->_mouseText[0] = 0;
		g_vm->_mouseInfo->setText(nullptr);
	}
}

bool ContainerView::gridDropInside(Point16 position) const {
	if (ModalWindow::_current || !Rect16(0, 0, _extent.width, _extent.height).ptInside(position))
		return false;
	const auto box = _window.getExtent();
	const auto absolute = position + Point16(box.x + _extent.x, box.y + _extent.y);
	gWindow *front = nullptr;
	for (auto it = g_vm->_toolBase->bottomWindowIterator();
		 it != g_vm->_toolBase->topWindowIterator(); ++it)
		if ((*it)->getExtent().ptInside(absolute))
			front = *it;
	return front == &_window;
}

void ContainerView::pointerDrag(gPanelMessage &msg) {
	if (_spellDragObject == Nothing || !msg._leftButton)
		return;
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

void ContainerView::dispatchDroppedObject(gPanelMessage &msg, GameObject *mouseObject,
										  GameObject *slotObject, uint16 mouseSet) {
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
}

void ContainerView::dispatchHeldObject(gPanelMessage &msg, GameObject *mouseObject,
									   GameObject *slotObject) {
	const auto mouseSet = mouseObject->containmentSet();
	if (g_vm->_mouseInfo->getIntent() == GrabInfo::kIntDrop) {
		dispatchDroppedObject(msg, mouseObject, slotObject, mouseSet);
		return;
	}
	if (g_vm->_mouseInfo->getIntent() == GrabInfo::kIntUse) {
		if (mouseSet & ProtoObj::kIsTangible) {
			usePhysical(msg, mouseObject, slotObject);
		} else if ((mouseSet & ProtoObj::kIsSpell) || (mouseSet & ProtoObj::kIsSkill)) {
			g_vm->_mouseInfo->replaceObject();
		} else {
			useConcept(msg, mouseObject, slotObject);
		}

		return;
	}
	// Invalid intent resets the held object.
	g_vm->_mouseInfo->replaceObject();
}

bool ContainerView::canStartSpellDrag(const gPanelMessage &msg, GameObject *slotObject,
									  GameObject *mouseObject) const {
	return _node.getType() == ContainerNode::kMentalType && _node._mindType == 1 && slotObject &&
		   !mouseObject && msg._leftButton && !msg._rightButton && !msg._doubleClick &&
		   isReorderableSpell(slotObject);
}

bool ContainerView::pointerHit(gPanelMessage &msg) {
	GameObject *mouseObject;
	GameObject *slotObject;

	slotObject = pickObject(msg._pickPos);
	mouseObject = g_vm->_mouseInfo->getObject();

	if (!g_vm->_mouseInfo->getDoable())
		return false;
	const bool reorderCandidate = canStartSpellDrag(msg, slotObject, mouseObject);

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

void ContainerView::releaseSpellDrag(gPanelMessage &msg) {
	if (!_spellDragging) {
		// A press/release without a drag retains the original click-to-use cursor.
		auto object = validSpellDrag() ? GameObject::objectAddress(_spellDragObject) : nullptr;
		cancelSpellDrag();
		if (object)
			clickOn(msg, nullptr, object);

		return;
	}

	if (validSpellDrag() && gridDropInside(msg._pickPos)) {
		reorderSpellAt(msg._pickPos);
	}
	cancelSpellDrag();
	_wheelRemainder = 0;
	g_vm->_cnm->_alreadyDone = true;
	_window.update(_extent);
	if (gridDropInside(msg._pickPos))
		updateMouseText(msg._pickPos);
}

void ContainerView::pointerRelease(gPanelMessage &msg) {
	releaseSpellDrag(msg);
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
		int32 rate = (g_vm->_cnm->_amountIndY - msg._pickAbsPos.y);

		rate = rate * ((rate > 0) ? rate : -rate);

		//  Add to the amount accumulator based on the mouse position
		g_vm->_cnm->_amountAccumulator += rate / 4;

		//  Take the top bits of the amount accumulator and add to
		//  the mergeable amount.
		g_vm->_cnm->_numPicked =
			clamp(1, g_vm->_cnm->_numPicked + (g_vm->_cnm->_amountAccumulator >> 8),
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
void ContainerView::clickOn(gPanelMessage &, GameObject *, GameObject *cObj) {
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
void ContainerView::dblClickOn(gPanelMessage &, GameObject *mObj, GameObject *) {
	if (mObj != nullptr) {
		ObjectID possessor = mObj->possessor();
		ProtoObj *proto = mObj->proto();
		PlayerActorID pID;

		//  Only player actors can be possessors as far as the UI is concerned
		if (actorIDToPlayerID(possessor, pID) == false)
			possessor = Nothing;

		g_vm->_mouseInfo->replaceObject(); // Put Object Back
		if (!(proto->setUseCursor(mObj->thisID()))) {
			MotionTask::useObject(possessor == Nothing
									  ? *getCenterActor()
									  : *(Actor *)GameObject::objectAddress(possessor),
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
static bool compatibleSwapMember(GameObject *item, const PhysicalSwap &swap,
								 const TilePoint &slot) {
	if (item->proto() != swap.target->proto())
		return false;
	if (item != swap.target && slot.z != 0)
		return false;
	return true;
}

static bool sameInventoryCell(const TilePoint &a, const TilePoint &b) {
	return a.u == b.u && a.v == b.v;
}

static bool collectSwapStack(GameObject *container, const PhysicalSwap &swap,
							 Native::Array<GameObject *> &destination) {
	ContainerIterator children(container);
	GameObject *item;
	while (children.next(&item) != Nothing) {
		if (item == swap.source || (item->containmentSet() & ProtoObj::kIsEnchantment))
			continue;
		const auto slot = item->getLocation();
		if (sameInventoryCell(slot, swap.from))
			return false;
		if (!sameInventoryCell(slot, swap.to))
			continue;
		if (!compatibleSwapMember(item, swap, slot))
			return false;
		destination.push_back(item);
	}
	return !destination.empty() && swap.target->getLocation().z == int(destination.size());
}

// Reordering is local to one physical container; normal drop actions retain priority.
bool ContainerView::validPhysicalSwap(GameObject *source, GameObject *target, TilePoint slot,
                                      int16 count) {
	if (target == nullptr || target == source)
		return false;
	if (target->parent() != _containerObject || source->isMoving() || target->isMoving())
		return false;
	return getObject(slot) == target && isSwapTarget(source, target) &&
	       isWholeSwapSource(source, count);
}

static void moveSwapStack(GameObject *source, const TilePoint &from, const TilePoint &to,
						  const Native::Array<GameObject *> &destination) {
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
}

bool ContainerView::canSwapInView(Point16 position, GameObject *source) const {
	if (_node.getType() != ContainerNode::kPhysicalType || !_node.isAccessable(getCenterActorID()))
		return false;
	return gridDropInside(position) && source->parent() == _containerObject;
}

static bool validSwapSlot(const TilePoint &slot, int rows, int columns) {
	return slot.u >= 0 && slot.u < rows && slot.v >= 0 && slot.v < columns;
}

bool ContainerView::trySwapPhysical(Point16 position, GameObject *source, GameObject *target,
									int16 count) {
	if (!canSwapInView(position, source))
		return false;
	const auto from = source->getLocation();
	const auto to = pickObjectSlot(position);
	if (!validSwapSlot(from, _totalRows, _visibleCols))
		return false;
	if (sameInventoryCell(from, to))
		return true;
	if (!validPhysicalSwap(source, target, to, count))
		return false;

	// A picked item may leave a stack behind. Never overwrite that source slot.
	Native::Array<GameObject *> destination;
	if (!collectSwapStack(_containerObject, {source, target, from, to}, destination))
		return false;
	moveSwapStack(source, from, to, destination);
	source->updateImage(_containerObject->thisID());
	g_vm->_cnm->_lastPickedObjectID = Nothing;
	g_vm->_cnm->_lastPickedObjectQuantity = -1;
	updateMouseText(position);
	return true;
}

// drop a physical object
void ContainerView::dropPhysical(gPanelMessage &msg, GameObject *mObj, GameObject *cObj,
								 int16 num) {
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
		Actor *centerActor = getCenterActor();
		Location loc(pickObjectSlot(msg._pickPos), _containerObject->thisID());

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
void ContainerView::usePhysical(gPanelMessage &msg, GameObject *mObj, GameObject *cObj) {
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
void ContainerView::useConcept(gPanelMessage &msg, GameObject *mObj, GameObject *cObj) {
	assert(g_vm->_mouseInfo->getObject() == mObj);
	assert(mObj->containmentSet() & ProtoObj::kIsIntangible);

	g_vm->_mouseInfo->replaceObject();

	//  Determine if this object can go into this container
	if (_containerObject->canContain(mObj->thisID())) {
		ObjectID centerActorID = getCenterActorID();

		if (cObj == nullptr) {
			//  If there is no object already in this slot drop the
			//  mouse object here

			Location loc(pickObjectSlot(msg._pickPos), _containerObject->thisID());

			mObj->drop(centerActorID, loc);
		} else
			//  If there is an object here drop the mouse object onto it
			mObj->dropOn(centerActorID, cObj->thisID());

		g_vm->_cnm->_alreadyDone = true;
	}
}

// Use Spell or Skill
void ContainerView::useSpell(gPanelMessage &msg, GameObject *mObj, GameObject *cObj) {
	useConcept(msg, mObj, cObj);
}

//  Determine if the mouse is pointing at a new object, and if so,
//  adjust the mouse text
} // namespace Saga2
