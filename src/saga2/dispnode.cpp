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
#include "saga2/blitters.h"
#include "saga2/detection.h"
#include "saga2/spelshow.h"
#include "saga2/player.h"
#include "saga2/sensor.h"
#include "saga2/mouseimg.h"

namespace Saga2 {

uint8 bubbleColorTable[] = { 1, 0, 0, 0 };

DisplayNode                     *DisplayNodeList::_head;

bool                            centerActorIndicatorEnabled;

/* ===================================================================== *
   Imports
 * ===================================================================== */

extern WorldMapData *mapList;

extern StaticPoint16 fineScroll;

extern SpriteSet    *objectSprites,        // object sprites
                    *spellSprites;        // spell effect sprites

ActorAppearance     *tempAppearance;        // test structure

/* ===================================================================== *
   Test spell crap
 * ===================================================================== */

bool InCombatPauseKludge();
//void updateSpellPos( int32 delTime );

//-----------------------------------------------------------------------
//	build the list of stuff to draw (like guns)

uint8 identityColors[256] = {
	0,   1,   2,   3,   4,   5,   6,   7,   8,   9,  10,  11,  12,  13,  14,  15,
	16,  17,  18,  19,  20,  21,  22,  23,  24,  25,  26,  27,  28,  29,  30,  31,
	32,  33,  34,  35,  36,  37,  38,  39,  40,  41,  42,  43,  44,  45,  46,  47,
	48,  49,  50,  51,  52,  53,  54,  55,  56,  57,  58,  59,  60,  61,  62,  63,
	64,  65,  66,  67,  68,  69,  70,  71,  72,  73,  74,  75,  76,  77,  78,  79,
	80,  81,  82,  83,  84,  85,  86,  87,  88,  89,  90,  91,  92,  93,  94,  95,
	96,  97,  98,  99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
	112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
	128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
	144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
	160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
	176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191,
	192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207,
	208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223,
	224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239,
	240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255
};

//-----------------------------------------------------------------------
//	build the list of stuff to draw (like guns)

void buildDisplayList() {
	g_vm->_mainDisplayList->buildObjects(true);
	g_vm->_activeSpells->buildList();
}

//-----------------------------------------------------------------------
//	Update all objects which have no motion task

void updateObjectAppearances(int32 deltaTime) {
	g_vm->_mainDisplayList->updateOStates(deltaTime);
#ifdef WEWANTSPELLSTOSTOPINCOMBAT
	if (!InCombatPauseKludge())
#endif
		g_vm->_activeSpells->updateStates(deltaTime);
}

//-----------------------------------------------------------------------
//	Draw all sprites on the display list

void drawDisplayList() {
	g_vm->_mainDisplayList->draw();
}

void  DisplayNodeList::init(uint16 s) {
	for (int i = 0; i < s; i++) {
		_displayList[i]._efx = nullptr;
		_displayList[i]._nextDisplayed = nullptr;
		_displayList[i]._object = nullptr;
		_displayList[i]._type = kNodeTypeObject;
	}
}
//-----------------------------------------------------------------------
// DisplayNode stuff

DisplayNode::DisplayNode() {
	_nextDisplayed = nullptr;
	_sortDepth = 0;
	_object = nullptr;
	_flags = 0;                  // various flags
	_type = kNodeTypeObject;
	_efx = nullptr;
}

TilePoint DisplayNode::SpellPos() {
	if (_efx)
		return _efx->_current;
	return Nowhere;
}


inline void DisplayNode::updateEffect(const int32 deltaTime) {
	if (_efx)   _efx->updateEffect(deltaTime);
}

//-----------------------------------------------------------------------
//	Update router

void DisplayNodeList::updateOStates(const int32 deltaTime) {
	if (_count)
		for (uint16 i = 0; i < _count; i++)
			_displayList[i].updateObject(deltaTime);
}

void DisplayNodeList::updateEStates(const int32 deltaTime) {
	if (_count)
		for (uint16 i = 0; i < _count; i++)
			_displayList[i].updateEffect(deltaTime);
}

//-----------------------------------------------------------------------
//	Draw router

void DisplayNodeList::draw() {
	DisplayNode     *dn;
	SpriteSet       *objectSet,
	                *spellSet;

	objectSet = objectSprites;
	if (objectSet == nullptr)
		error("Object sprites have been dumped!\n");

	if (g_vm->getGameId() == GID_FTA2) {
		spellSet = spellSprites;
		if (spellSet == nullptr)
			error("Spell sprites have been dumped!\n");
	}

	for (dn = DisplayNodeList::_head; dn; dn = dn->_nextDisplayed) {
		if (dn->_type == kNodeTypeEffect)
			dn->drawEffect();
		else
			dn->drawObject();
	}
}

//-----------------------------------------------------------------------
//	This routine searches through the map and finds the 64
//	objects or actors which are closest to the center view point.

static void releaseDistantAppearance(GameObject *obj, int16 loadDist) {

	TilePoint objLoc = obj->getLocation();
	int16 dist;

	//  Compute distance from object to screen center.
	dist = ABS(viewCenter.u - objLoc.u) + ABS(viewCenter.v - objLoc.v);

	//  Determine if the object is beyond the screen threshold
	if (dist < loadDist && obj->IDParent() == currentWorld->thisID())
		return;

	//  Mark this object as being off-screen
	obj->setOnScreen(false);

	//  If it's an actor
	if (!isActor(obj))
		return;
	Actor *a = (Actor *)obj;

	//  Release the actor appearance if loaded
	if (a->_appearance != nullptr) {
		ReleaseActorAppearance(a->_appearance);
		a->_appearance = nullptr;
	}
}

static void ensureActorAppearance(Actor &actor) {
	if (actor._appearance == nullptr)
		actor._appearance = LoadActorAppearance(actor._appearanceID, kSprStandBank);
}

// Keep the nearest objects. Equal distances retain iteration order.
static void insertByDisplayDistance(GameObject **objects, int16 *distances, int16 &count,
                                    int limit, GameObject *object, int16 distance) {
	int index = count;
	while (index > 0 && distance < distances[index - 1]) {
		distances[index] = distances[index - 1];
		objects[index] = objects[index - 1];
		--index;
	}
	if (index >= limit)
		return;
	distances[index] = distance;
	objects[index] = object;
	if (count < limit)
		++count;
}

void DisplayNodeList::buildObjects(bool fromScratch) {
	GameObject      *sortList[kMaxWideDisplayed + 1];
	int16           distList[kMaxWideDisplayed + 1];
	const int maxDisplayed = Native::activeDisplayMode == Native::DisplayMode::Widescreen
	                       ? kMaxWideDisplayed : kMaxDisplayed;
	int16           sortCount = 0;
	int16           i;
	int16           viewSize = Native::displayLayout().mapHeight;

	//  Distance at which characters should be loaded.
	int16           loadDist = viewSize + viewSize / 2;

	//  Run through list generated from previous incarnation,
	//  and put to bed all actors which are too far away from the
	//  view region.

	for (i = 0; i < _count; i++)
		releaseDistantAppearance(_displayList[i]._object, loadDist);

	if (currentWorld == nullptr) return;

	DispRegionObjectIterator    iter(currentWorld, viewCenter, loadDist);
	GameObject *obj = nullptr;
	ObjectID id;
	int16 dist = 0;
	Actor *centerActor = getCenterActor();

	if (fromScratch)
		//  Reset the list...
		DisplayNodeList::_head = nullptr;

	for (id = iter.first(&obj, &dist);
	        id != Nothing;
	        id = iter.next(&obj, &dist)) {
		//  Of object is anywhere near screen center,
		//  then insert object into array, sorted by
		//  distance.

		//  Also, don't add object to display list if it's
		//  invisible.
		if (obj->isInvisible())
			continue;
		//  Special processing for actors to "wake up"
		if (isActor(id)) {
			Actor *a = (Actor *)obj;

			//  If actor is newly entered to the arena
			//  (appearance == NULL), then load the
			//  actor's appearance.
			ensureActorAppearance(*a);
		}

		insertByDisplayDistance(sortList, distList, sortCount, maxDisplayed, obj, dist);
	}

	//  Build display nodes for each of the objects.

	_count = sortCount;

	for (i = 0; i < sortCount; i++) {
		DisplayNode *dn = &_displayList[i];
		GameObject  *ob = sortList[i];
		DisplayNode **search;
		TilePoint oLoc = ob->getLocation();
		dn->_nextDisplayed = nullptr;
		dn->_object = ob;

		dn->_type = kNodeTypeObject;

		dn->_flags = 0;
		if (centerActorIndicatorEnabled
		        &&  isActor(dn->_object)
		        && ((Actor *)dn->_object) == centerActor)
			dn->_flags |= DisplayNode::kDisplayIndicator;

		//  Various test data
//		dn->spriteFrame = 0;

		//  Convert object coordinates to screen coords
		TileToScreenCoords(oLoc, dn->_screenCoords);

		//  REM: At this point we could reject some more off-screen
		//  objects.

		//  Set the sort depth for this object
		dn->_sortDepth = dn->_screenCoords.y + oLoc.z / 2;

		//  Find where we belong on the sorted list
		for (search = &DisplayNodeList::_head;
		        *search;
		        search = &(*search)->_nextDisplayed) {
			if ((*search)->_sortDepth >= dn->_sortDepth) break;
		}

		//  Insert into the sorted list
		dn->_nextDisplayed = *search;
		*search = dn;
	}
}

//-----------------------------------------------------------------------
//	Update normal objects

void DisplayNode::updateObject(const int32 deltaTime) {
	GameObject  *obj = _object;

	if (obj->isMoving()) return;

	if (isActor(obj)) {
		Actor   *a = (Actor *)obj;

		a->updateAppearance(deltaTime);
	}
}

//-----------------------------------------------------------------------
//	Draw sprites for normal objects
void DisplayNodeList::buildEffects(bool) {
	if (!_count)
		return;
	for (int i = 0; i < _count; i++) {
		DisplayNode *dn = DisplayNodeList::_head;

		if (_displayList[i]._efx->isHidden() || _displayList[i]._efx->isDead())
			continue;
		// make sure it knows it's not a real object
		_displayList[i]._type = kNodeTypeEffect;

		_displayList[i]._sortDepth = _displayList[i]._efx->_screenCoords.y + _displayList[i]._efx->_current.z / 2;
		if (dn) {
			int32 sd = _displayList[i]._sortDepth;
			while (dn->_nextDisplayed && dn->_nextDisplayed->_sortDepth <= sd)
				dn = dn->_nextDisplayed;
		}

		if (dn == DisplayNodeList::_head) {
			_displayList[i]._nextDisplayed = DisplayNodeList::_head;
			DisplayNodeList::_head = &_displayList[i];
		} else {
			_displayList[i]._nextDisplayed = dn->_nextDisplayed;
			dn->_nextDisplayed = &_displayList[i];
		}

	}
}

bool DisplayNodeList::dissipated() {
	if (_count) {
		for (int i = 0; i < _count; i++) {
			if (_displayList[i]._efx && !_displayList[i]._efx->isDead())
				return false;
		}
	}
	return true;
}

//-----------------------------------------------------------------------
//	Draw sprites for spell effects
//
//  NOTE : all spell effects currently use the center actor for their
//         sprites.

void DisplayNode::drawEffect() {
	if (_efx)   _efx->drawEffect();
}

void Effectron::drawEffect() {
	ColorTable      eColors;                // colors for object
	bool obscured = false;
	Point16         drawPos;
	TilePoint       objCoords = SpellPos();
	SpriteComponent scList[3],
	                *sc;

	if (isHidden() || isDead())
		return;

	drawPos.x = _screenCoords.x + fineScroll.x;
	drawPos.y = _screenCoords.y + fineScroll.y;

	//  Reject any sprites which fall off the edge of the screen.
	if (drawPos.x < -32
	        || drawPos.x > kTileRectX + Native::displayLayout().mapWidth + 32
	        || drawPos.y < -32
	        || drawPos.y > kTileRectY + Native::displayLayout().mapHeight + 100) {
		//  Disable hit-test on the object's box
		_hitBox.width = -1;
		_hitBox.height = -1;
		return;
	}

	TileToScreenCoords(objCoords, _screenCoords);

	sc = &scList[0];
	//sc->sp = (*spellSprites)->sprite( spriteID() );
	sc->sp = spellSprites->sprite(spriteID());   //tempSpellSpriteIDs[rand()%39] );
	sc->offset.x = scList->offset.y = 0;

	(*g_vm->_sdpList)[_parent->_spell]->getColorTranslation(eColors, this);

	sc->colorTable = eColors;
	sc->flipped = false;

	obscured = (visiblePixelsInSprite(sc->sp,
	                                  sc->flipped,
	                                  sc->colorTable,
	                                  drawPos,
	                                  _current,
	                                  0) <= 5);

	DrawCompositeMaskedSprite(
	    g_vm->_backPort,
	    scList,
	    1,
	    drawPos,
	    objCoords,
	    ((obscured) &&    //objectFlags & GameObject::kObjectObscured ) &&
	     0
	     ? kSprFXGhosted : kSprFXTerrainMask));

}

/* ===================================================================== *
   Misc. functions
 * ===================================================================== */

//-----------------------------------------------------------------------
//	Enable or disable the center actor indicator

void setCenterActorIndicator(bool enabled) {
	centerActorIndicatorEnabled = enabled;
}

} // end of namespace Saga2
