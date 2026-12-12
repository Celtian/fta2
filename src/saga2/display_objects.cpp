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
extern WorldMapData *mapList;
extern StaticPoint16 fineScroll;
extern SpriteSet *objectSprites, *spellSprites;
extern uint8 bubbleColorTable[4];
template <typename Sense> static void updateObjectSight(GameObject *object, Sense sense) {
	if (!object->isOnScreen())
		object->setOnScreen(true);
	else if (--object->_data.sightCtr != 0)
		return;

	SenseInfo info;
	if (sense(info))
		object->setSightedByCenter(true);
	else {
		object->setSightedByCenter(false);
		object->setObscured(false);
	}
	object->_data.sightCtr = 5;
}

struct ActorSpriteOrder {
	int16 body = 0, left = -2, right = -2, count = 1;
};

static void placeLeftHandSprite(ActorSpriteOrder &order, int16 poseFlags) {
	order.count++;
	if (poseFlags & ActorPose::kLeftObjectInFront) {
		order.left = 1;
	} else {
		order.left = 0;
		order.body = 1;
	}
}

static ActorSpriteOrder actorSpriteOrder(const Actor &actor, int16 poseFlags) {
	ActorSpriteOrder order;
	if (actor._leftHandObject != Nothing)
		placeLeftHandSprite(order, poseFlags);
	if (actor._rightHandObject == Nothing)
		return order;
	order.count++;
	if (poseFlags & ActorPose::kRightObjectInFront) {
		if (order.left == 1 && poseFlags & ActorPose::kLeftOverRight) {
			order.left = 2;
			order.right = 1;
		} else {
			order.right = order.count - 1;
		}
		return order;
	}
	if (order.left == 0 && poseFlags & ActorPose::kLeftOverRight) {
		order.right = 0;
		order.left = 1;
		order.body = 2;
		return order;
	}
	order.right = 0;
	order.body++;
	if (order.left != -2)
		order.left++;
	return order;
}

static bool prepareActorPose(Actor *a, ActorAppearance *aa) {
	ActorAnimation *anim;
	ActorPose *pose;
	if (aa == nullptr)
		return false;

	//  Fetch the animation series, and determine which
	//  pose in the series is the current one.
	anim = aa->animation(a->_currentAnimation);
	pose = aa->pose(anim, a->_currentFacing, a->_currentPose);

	if (anim == nullptr)
		return false;

	assert(anim->start[0] < 10000);
	assert(anim->start[1] < 10000);
	assert(anim->start[2] < 10000);

	assert(pose->rightObjectOffset.x < 1000);
	assert(pose->rightObjectOffset.x > -1000);
	assert(pose->rightObjectOffset.y < 1000);
	assert(pose->rightObjectOffset.y > -1000);

	assert(pose->leftObjectOffset.x < 1000);
	assert(pose->leftObjectOffset.x > -1000);
	assert(pose->leftObjectOffset.y < 1000);
	assert(pose->leftObjectOffset.y > -1000);

	//          washHandle( aa->spriteBanks[pose->actorFrameBank] );

	//  If the new sprite is loaded, then we can go
	//  ahead and show it. If it's not, then we can
	//  pause for a frame or two until it is loaded.
	//  However, if the previous frame isn't loaded
	//  either, then we need to go ahead and force
	//  the new frame to finish loaded (handled by
	//  lockResource())
	if (aa->isBankLoaded(pose->actorFrameBank) || !aa->isBankLoaded(a->_poseInfo.actorFrameBank)) {
		ActorPose pTemp = *pose;

		//  Initiate a load of the sprite bank needed.
		/*  if (!RHandleLoading(
					(RHANDLE)(aa->spriteBanks[pose->actorFrameBank]) ))
			{
				aa->loadSpriteBanks( (1<<pose->actorFrameBank) );
			} */

		aa->requestBank(pose->actorFrameBank);

		//  Indicate that animation is OK.
		a->_animationFlags &= ~kAnimateNotLoaded;

		//  Set up which bank and frame to use.
		a->_poseInfo = pTemp;
	} else {
		//  Indicate that animation isn't loaded
		a->_animationFlags |= kAnimateNotLoaded;

		//  Initiate a load of the sprite bank needed.
		/*  if (!RHandleLoading(
					(RHANDLE)(aa->spriteBanks[pose->actorFrameBank]) ))
			{
				aa->loadSpriteBanks( (1<<pose->actorFrameBank) );
			}
			*/
		aa->requestBank(pose->actorFrameBank);
	}
	return true;
}

struct HeldSpriteSide {
	bool right;
	int16 poseFlags;
};

static void prepareHeldSprite(SpriteComponent &component, Actor &actor, uint8 *colors,
							  HeldSpriteSide side) {
	const bool right = side.right;
	GameObject *object =
		GameObject::objectAddress(right ? actor._rightHandObject : actor._leftHandObject);
	ProtoObj *proto = object->proto();
	object->getColorTranslation(colors);
	component.sp = proto->getOrientedSprite(object, right ? actor._poseInfo.rightObjectIndex
														  : actor._poseInfo.leftObjectIndex);
	assert(component.sp != nullptr);
	if (right) {
		assert(component.sp->size.x > 0);
		assert(component.sp->size.y > 0);
		assert(component.sp->size.x < 255);
		assert(component.sp->size.y < 255);
	}
	component.offset = right ? actor._poseInfo.rightObjectOffset : actor._poseInfo.leftObjectOffset;
	assert(component.offset.x < 1000);
	assert(component.offset.x > -1000);
	assert(component.offset.y < 1000);
	assert(component.offset.y > -1000);
	component.colorTable = colors;
	component.flipped =
		side.poseFlags & (right ? ActorPose::kRightObjectFlipped : ActorPose::kLeftObjectFlipped);
}

static bool spriteOutsideViewport(const Point16 &position, int width, int baseline, int height) {
	return position.x < -width ||
		   position.x > kTileRectX + Native::displayLayout().mapWidth + width ||
		   position.y < -baseline ||
		   position.y > kTileRectY + Native::displayLayout().mapHeight + height;
}

static bool aboveRippedRoof(const TilePoint &objCoords) {
	TilePoint tCoords, mCoords;
	MetaTile *mt;
	RipTable *rt;
	tCoords.u = (objCoords.u >> kTileUVShift) & kPlatMask;
	tCoords.v = (objCoords.v >> kTileUVShift) & kPlatMask;
	mCoords.u = objCoords.u >> (kTileUVShift + kPlatShift);
	mCoords.v = objCoords.v >> (kTileUVShift + kPlatShift);
	mCoords.z = 0;

	//  Do not display objects that are on a ripped roof
	if ((mt = mapList[g_vm->_currentMapNum].lookupMeta(mCoords)) != nullptr) {
		if ((rt = mt->ripTable(g_vm->_currentMapNum)) != nullptr) {
			if (objCoords.z >= rt->zTable[tCoords.u][tCoords.v]) {
				return true;
			}
		}
	}
	return false;
}

void DisplayNode::drawObject() {
	const int maxSpriteWidth = (g_vm->getGameId() == GID_FTA2) ? 32 : 320;
	const int maxSpriteHeight = (g_vm->getGameId() == GID_FTA2) ? 120 : 320;
	const int maxSpriteBaseLine = (g_vm->getGameId() == GID_FTA2) ? 16 : 50;

	ColorTable mainColors, // colors for object
		leftColors,		   // colors for left-hand object
		rightColors;	   // colors for right-hand object
	SpriteComponent scList[3], *sc;
	int16 bodyIndex, // drawing order of body
		leftIndex,	 // drawing order of left
		rightIndex,	 // drawing order of right
		partCount;	 // number of sprite parts
	bool ghostIt = false;
	GameObject *obj = _object;
	ProtoObj *proto = obj->proto();
	Point16 drawPos;
	SpriteSet *ss;
	Sprite *bodySprite;
	ActorAppearance *aa = nullptr;
	SpriteSet *sprPtr = nullptr;

	TilePoint objCoords = obj->getLocation(), tCoords, mCoords;
	MetaTile *mt;
	RipTable *rt;

	if (aboveRippedRoof(objCoords)) {
		_hitBox.width = _hitBox.height = -1;
		obj->setOnScreen(false);
		obj->setObscured(false);
		return;
	}

	TileToScreenCoords(objCoords, _screenCoords);

	drawPos.x = _screenCoords.x + fineScroll.x;
	drawPos.y = _screenCoords.y + fineScroll.y;

	//  If it's an object, then the drawing is fairly straight
	//  forward.
	if (isObject(obj)) {
		ObjectSpriteInfo sprInfo;

		//  Reject any sprites which fall off the edge of the screen.
		if (spriteOutsideViewport(drawPos, 32, 32, 100)) {
			//  Disable hit-test on the object's box
			_hitBox.width = -1;
			_hitBox.height = -1;

			//  Mark as being off screen
			obj->setOnScreen(false);
			obj->setObscured(false);
			return;
		}

		updateObjectSight(obj, [obj](SenseInfo &info) {
			return getCenterActor()->canSenseSpecificObject(info, kMaxSenseRange, obj->thisID());
		});

		//  Figure out which sprite to show
		sprInfo = proto->getSprite(obj, ProtoObj::kObjOnGround);

		//  Build the color translation table for the object
		obj->getColorTranslation(mainColors);

		//  Fill in the SpriteComponent structure
		sc = &scList[0];
		sc->sp = sprInfo.sp;
		sc->offset.x = scList->offset.y = 0;
		sc->colorTable = mainColors;

		sc->flipped = sprInfo.flipped;

		partCount = 1;
		bodyIndex = 0;

	} else {
		Actor *a = (Actor *)obj;
		int16 poseFlags;

		if (!a->isDead() && objCoords.z < -proto->height - 8) {
			//  The actor is under water so display the bubbles sprite
			drawPos.y += objCoords.z;
			objCoords.z = 0;

			//  Disable hit-test on the object's box
			_hitBox.width = -1;
			_hitBox.height = -1;

			//  Reject any sprites which fall off the edge of the screen.
			if (spriteOutsideViewport(drawPos, maxSpriteWidth, maxSpriteBaseLine,
									  maxSpriteHeight)) {
				//  Mark as being off screen
				a->setOnScreen(false);
				a->setObscured(false);
				return;
			}

			buildColorTable(mainColors, bubbleColorTable, ARRAYSIZE(bubbleColorTable));

			if (a->_kludgeCount < 0 || ++a->_kludgeCount >= kBubbleSpriteCount)
				a->_kludgeCount = 0;

			sc = &scList[0];
			sc->sp = spellSprites->sprite(kBaseBubbleSpriteIndex + a->_kludgeCount);
			sc->offset.x = scList->offset.y = 0;
			sc->colorTable = mainColors;
			sc->flipped = false;

			partCount = 1;
			bodyIndex = 0;
		} else {
			//  Reject any sprites which fall off the edge of the screen.
			if (spriteOutsideViewport(drawPos, maxSpriteWidth, maxSpriteBaseLine,
									  maxSpriteHeight)) {
				//  Disable hit-test on the object's box
				_hitBox.width = -1;
				_hitBox.height = -1;

				//  Mark as being off screen
				a->setOnScreen(false);
				a->setObscured(false);
				return;
			}

			if (a->hasEffect(kActorInvisible)) {
				if (!isPlayerActor(a) && !(getCenterActor()->hasEffect(kActorSeeInvis))) {
					_hitBox.width = -1;
					_hitBox.height = -1;
					return;
				}
				ghostIt = true;
			}

			updateObjectSight(a, [a](SenseInfo &info) {
				return getCenterActor()->canSenseSpecificActor(info, kMaxSenseRange, a);
			});

			aa = a->_appearance;

			if (!prepareActorPose(a, aa))
				return;

			//  For actors, start by assuming that the actor has
			//  nothing in either hand.

			poseFlags = a->_poseInfo.flags;

			a->getColorTranslation(mainColors);

			//  Do various tests to see what the actor is
			//  carrying in each hand, and what drawing
			//  order should be used for these objects.

			const auto order = actorSpriteOrder(*a, poseFlags);
			bodyIndex = order.body;
			leftIndex = order.left;
			rightIndex = order.right;
			partCount = order.count;

			//  REM: Locking bug...

			//          ss = (SpriteSet *)RLockHandle( aa->sprites );
			sprPtr = aa->_spriteBanks[a->_poseInfo.actorFrameBank];
			ss = sprPtr;
			if (ss == nullptr)
				return;

			//  Fill in the SpriteComponent structure for body
			sc = &scList[bodyIndex];
			assert(a->_poseInfo.actorFrameIndex < ss->count);
			sc->sp = ss->sprite(a->_poseInfo.actorFrameIndex);
			sc->offset.x = sc->offset.y = 0;
			//  Color remapping info
			sc->colorTable = mainColors;
			//          sc->colorTable = aa->schemeList ? mainColors : identityColors;
			sc->flipped = (poseFlags & ActorPose::kActorFlipped);

			assert(sc->sp != nullptr);
			assert(sc->sp->size.x > 0);
			assert(sc->sp->size.y > 0);
			assert(sc->sp->size.x < 255);
			assert(sc->sp->size.y < 255);

			//  If we were carrying something in the left hand,
			//  then fill in the component structure for it.
			if (leftIndex >= 0) {
				prepareHeldSprite(scList[leftIndex], *a, leftColors, {false, poseFlags});
			}

			//  If we were carrying something in the right hand,
			//  then fill in the component structure for it.
			if (rightIndex >= 0) {
				prepareHeldSprite(scList[rightIndex], *a, rightColors, {true, poseFlags});
			}
		}
	}

	if (!ghostIt && obj->isGhosted())
		ghostIt = true;

	int16 effectFlags = 0;
	bool obscured;

	if (ghostIt)
		effectFlags |= kSprFXGhosted;

	if (obj->isSightedByCenter() && objRoofRipped(obj))
		effectFlags |= kSprFXGhostIfObscured;

	effectFlags |= kSprFXTerrainMask;

	DrawCompositeMaskedSprite(g_vm->_backPort, scList, partCount, drawPos, objCoords, effectFlags,
							  &obscured);

	if (effectFlags & kSprFXGhostIfObscured)
		obj->setObscured(obscured);

	//  Record the extent box that the sprite was drawn
	//  at, in order to facilitate mouse picking functions
	//  later on in the event loop.
	bodySprite = scList[bodyIndex].sp;
	_hitBox.x = drawPos.x +
				(scList[bodyIndex].flipped ? -bodySprite->size.x - bodySprite->offset.x
										   : bodySprite->offset.x) -
				fineScroll.x;
	_hitBox.y = drawPos.y + bodySprite->offset.y - fineScroll.y;
	_hitBox.width = bodySprite->size.x;
	_hitBox.height = bodySprite->size.y;

	if (_flags & kDisplayIndicator) {
		Point16 indicatorCoords;
		gPixelMap &indicator = *mouseCursors[kMouseCenterActorIndicatorImage];

		indicatorCoords.x = _hitBox.x + fineScroll.x + (_hitBox.width - indicator._size.x) / 2;
		indicatorCoords.y = _hitBox.y + fineScroll.y - indicator._size.y - 2;

		TBlit(g_vm->_backPort._map, &indicator, indicatorCoords.x, indicatorCoords.y);
	}
}

//-----------------------------------------------------------------------
//	Do mouse hit-test on objects

ObjectID pickObject(const StaticPoint32 &mouse, StaticTilePoint &objPos) {
	DisplayNode *dn;
	ObjectID result = Nothing;
	int32 dist = maxint32;
	SpriteSet *objectSet;

	objectSet = objectSprites;
	if (objectSet == nullptr)
		error("Object sprites have been dumped!");

	for (dn = DisplayNodeList::_head; dn; dn = dn->_nextDisplayed) {
		if (dn->_type != kNodeTypeObject)
			continue;

		GameObject *obj = dn->_object;

		if (obj->parent() != currentWorld || !dn->_hitBox.ptInside(mouse.x, mouse.y))
			continue;

		TilePoint loc = obj->getLocation();
		int32 newDist = loc.u + loc.v;

		if (newDist >= dist)
			continue;

		Point16 testPoint;
		SpriteSet *ss;
		Sprite *spr;
		ActorAppearance *aa = nullptr;
		SpriteSet *sprPtr = nullptr;
		bool flipped = true;

		testPoint.x = mouse.x - dn->_hitBox.x;
		testPoint.y = mouse.y - dn->_hitBox.y;

		//  If it's an object, then the test is fairly straight
		//  forward.
		if (isObject(obj)) {
			ObjectSpriteInfo sprInfo;

			sprInfo = obj->proto()->getSprite(obj, ProtoObj::kObjOnGround);
			spr = sprInfo.sp;
			flipped = sprInfo.flipped;
		} else {
			Actor *a = (Actor *)obj;

			aa = a->_appearance;

			if (aa == nullptr)
				continue;

			sprPtr = aa->_spriteBanks[a->_poseInfo.actorFrameBank];
			ss = sprPtr;
			if (ss == nullptr)
				continue;

			spr = ss->sprite(a->_poseInfo.actorFrameIndex);
			flipped = (a->_poseInfo.flags & ActorPose::kActorFlipped) ? 1 : 0;
		}

		if (GetSpritePixel(spr, flipped, testPoint)) {
			dist = newDist;
			result = obj->thisID();
			objPos.set(loc.u, loc.v, loc.z);
			objPos.z += MAX(-spr->offset.y - testPoint.y, 0);
		} else if (result == Nothing) { //  If no object found yet
			Point16 testPoint2;
			int16 minX, maxX;

			//  Try checking a wider area for mouse hit

			testPoint2.y = testPoint.y;
			minX = MAX(0, testPoint.x - 6);
			maxX = MIN(dn->_hitBox.width - 1, testPoint.x + 6);

			//  scan a horizontal strip of the character for a hit.
			//  If we find a hit, go ahead and set result anyway
			//  If we later find a real hit, then it will overwrite
			//  the results of this one.
			for (testPoint2.x = minX; testPoint2.x <= maxX; testPoint2.x++) {
				if (GetSpritePixel(spr, flipped, testPoint2)) {
					result = obj->thisID();
					objPos.set(loc.u, loc.v, loc.z);
					objPos.z += MAX(-spr->offset.y - testPoint.y, 0);
					break;
				}
			}
		}
	}

	return result;
}

//-----------------------------------------------------------------------
//	Adds spell effects into the dispplay list
//
//  NOTE : all spell effects are currently placed behind any real stuff
//         they can also easily be placed in front

} // namespace Saga2
