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
#include "saga2/objects.h"
#include "saga2/grabinfo.h"
#include "saga2/contain.h"
#include "saga2/motion.h"
#include "saga2/player.h"
#include "saga2/script.h"
#include "saga2/document.h"
#include "saga2/magic.h"
#include "saga2/weapons.h"
#include "saga2/spellbuk.h"
#include "saga2/combat.h"
#include "saga2/tile.h"

#include "saga2/methods.r"
#include "saga2/pclass.r"

namespace Saga2 {

extern SpellStuff *spellBook;
extern uint8 identityColors[256];

#ifdef __WATCOMC__
#pragma off(unreferenced);
#endif

extern ObjectSoundFXs *objectSoundFXTable; // the global object sound effects table

#if DEBUG
extern bool massAndBulkCount;
#endif

/* ==================================================================== *
   WeaponProto class
 * ==================================================================== */

weaponID WeaponProto::getWeaponID() { return weaponDamage; }

uint16 WeaponProto::containmentSet() { return InventoryProto::containmentSet() | kIsWeapon; }

//  return the address of the sprite when held in hand
Sprite *WeaponProto::getOrientedSprite(GameObject *obj, int16 offset) {
	return weaponSprites[heldSpriteBase]->sprite(offset);
}

//-----------------------------------------------------------------------
//	Returns true if object in continuous use.

bool WeaponProto::isObjectBeingUsed(GameObject *obj) {
	ObjectID wielder = obj->possessor();

	if (wielder != Nothing) {
		Actor *a = (Actor *)GameObject::objectAddress(wielder);

		if (a->_rightHandObject == obj->thisID() || a->_leftHandObject == obj->thisID())
			return true;
	}
	return false;
}

/* ==================================================================== *
   MeleeWeaponProto
 * ==================================================================== */

//  Place weapon into right hand
static bool isTwoHandedWeapon(GameObject *weapon, ObjectID holder) {
	return weapon != nullptr && weapon->proto()->isTwoHanded(holder);
}

bool MeleeWeaponProto::useAction(ObjectID dObj, ObjectID enactor) {
	assert(isObject(dObj));
	assert(isActor(enactor));

	GameObject *dObjPtr = GameObject::objectAddress(dObj);
	Actor *a = (Actor *)GameObject::objectAddress(enactor);

	if (enactor != dObjPtr->IDParent())
		return false;

	if (dObj == a->_rightHandObject)
		a->holdInRightHand(Nothing);
	else {
		GameObject *leftHandObjectPtr;

		leftHandObjectPtr =
			a->_leftHandObject != Nothing ? GameObject::objectAddress(a->_leftHandObject) : nullptr;

		const bool twoHanded = dObjPtr->proto()->isTwoHanded(enactor);
		if (twoHanded || isTwoHandedWeapon(leftHandObjectPtr, enactor))
			a->holdInLeftHand(Nothing);

		a->holdInRightHand(dObj);
	}

	return true;
}

bool MeleeWeaponProto::useOnAction(ObjectID dObj, ObjectID enactor, ObjectID item) {
	if (item == enactor) // If Trying To Hurt Oneself Stop It!!!
		return false;

	return strike(dObj, enactor, item);
}

bool MeleeWeaponProto::strikeAction(ObjectID dObj, ObjectID enactor, ObjectID item) {
	assert(isObject(dObj));
	assert(isActor(enactor));
	assert(isObject(item) || isActor(item));

	GameObject *itemPtr = GameObject::objectAddress(item);
	ObjectSoundFXs *soundFXs;
	Actor *a = (Actor *)GameObject::objectAddress(enactor);
	Location ol = Location(a->getWorldLocation(), a->IDParent());

	if (itemPtr->acceptStrike(enactor, dObj, getSkillValue(enactor)))
		return true;

	soundFXs = &objectSoundFXTable[soundFXClass];

	makeCombatSound(soundFXs->soundFXMissed, ol);
	return false;
}

bool MeleeWeaponProto::damageAction(ObjectID dObj, ObjectID enactor, ObjectID target) {
	assert(isObject(dObj));
	assert(isActor(enactor));
	assert(isObject(target) || isActor(target));

	Actor *a = (Actor *)GameObject::objectAddress(enactor);
	ActorAttributes *effStats = a->getStats();
	WeaponStuff *ws = &getWeapon(getWeaponID());
	GameObject *targetPtr = GameObject::objectAddress(target);
	uint8 damageSoundID;
	Location ol = Location(a->getWorldLocation(), a->IDParent());

	damageSoundID = targetPtr->proto()->getDamageSound(objectSoundFXTable[soundFXClass]);

	if (damageSoundID != 0)
		makeCombatSound(damageSoundID, ol);

	ws->implement(a, targetPtr, GameObject::objectAddress(dObj),
				  effStats->getSkillLevel(kSkillIDBrawn));

	return true;
}

bool MeleeWeaponProto::acceptDamageAction(ObjectID, ObjectID, int8, effectDamageTypes dType, int8,
										  uint8, int8) {
	return true;
}

//  Determine if this type of weapon must be wielded with two hands
//  for the specified actor
bool MeleeWeaponProto::isTwoHanded(ObjectID attackerID) {
	assert(isActor(attackerID));

	Actor *attackerPtr = (Actor *)GameObject::objectAddress(attackerID);
	ActorProto *attackerProto = (ActorProto *)attackerPtr->proto();

	//  This weapon must be wielded in two hands if its bulk is greater
	//  than a quarter of the bulk of the wielder or if the actor does not
	//  have one handed fighing animation.
	return !attackerPtr->isActionAvailable(kActionSwingHigh) || bulk > attackerProto->bulk / 4;
}

//  Initiate a melee weapon attack motion
void MeleeWeaponProto::initiateAttack(ObjectID attacker, ObjectID target) {
	assert(isActor(attacker));
	assert(isObject(target) || isActor(target));

	Actor *attackerPtr = (Actor *)GameObject::objectAddress(attacker);
	GameObject *targetPtr = GameObject::objectAddress(target);

	//  Start the attack motion
	if (isTwoHanded(attacker))
		MotionTask::twoHandedSwing(*attackerPtr, *targetPtr);
	else
		MotionTask::oneHandedSwing(*attackerPtr, *targetPtr);
}

//  Initiate a melee weapon parry motion
void MeleeWeaponProto::initiateDefense(ObjectID defensiveObj, ObjectID defender,
									   ObjectID attacker) {
	assert(isObject(defensiveObj));
	assert(isActor(defender));
	assert(isActor(attacker));

	GameObject *weapon = GameObject::objectAddress(defensiveObj);
	Actor *defenderPtr = (Actor *)GameObject::objectAddress(defender),
		  *attackerPtr = (Actor *)GameObject::objectAddress(attacker);

	if (isTwoHanded(defender))
		MotionTask::twoHandedParry(*defenderPtr, *weapon, *attackerPtr);
	else
		MotionTask::oneHandedParry(*defenderPtr, *weapon, *attackerPtr);
}

//  Melee weapons can block an attack
bool MeleeWeaponProto::canBlock() { return true; }

//  Return a mask of bits indicating the directions relative to the
//  wielders facing in which this object can defend
uint8 MeleeWeaponProto::defenseDirMask() { return 1 << kDirUp; }

//-----------------------------------------------------------------------
//	Rate this weapon's goodness for a specified attack situation

uint8 MeleeWeaponProto::weaponRating(ObjectID weaponID_, ObjectID wielderID, ObjectID targetID) {
	assert(isActor(wielderID));
	assert(isObject(targetID) || isActor(targetID));

	Actor *wielder = (Actor *)GameObject::objectAddress(wielderID);

	//  If the wielder is on screen yet does not have the attack frames
	//  for this weapon then this weapon is useless
	if (wielder->_appearance != nullptr &&
		!wielder->isActionAvailable(fightStanceAction(wielderID)))
		return 0;

	GameObject *target = GameObject::objectAddress(targetID);
	int16 dist = (target->getLocation() - wielder->getLocation()).quickHDistance();
	uint8 rating = 0;

	if (dist < maximumRange)
		rating += kInRangeRatingBonus;
	//  Add in the value of the appropriate skill1
	rating += getSkillValue(wielderID);

	return rating;
}

// ------------------------------------------------------------------------
//	Return the fight stance approriate to this weapon

int16 MeleeWeaponProto::fightStanceAction(ObjectID actor) {
	return isTwoHanded(actor) ? kActionTwoHandSwingHigh : kActionSwingHigh;
}

// ------------------------------------------------------------------------
//	Given an object sound effect record, which sound should be made
//	when this object is damaged

uint8 MeleeWeaponProto::getDamageSound(const ObjectSoundFXs &soundFXs) {
	return soundFXs.soundFXParried;
}

//-----------------------------------------------------------------------
//	Determine if the specified object's 'use' slot is available within the
//	specified actor

bool MeleeWeaponProto::useSlotAvailable(GameObject *obj, Actor *a) {
	assert(isObject(obj) && obj->proto() == this);
	assert(isActor(a));

	if (a->_rightHandObject != Nothing) {
		assert(isObject(a->_rightHandObject));
		return false;
	}
	if (a->_leftHandObject == Nothing)
		return true;

	assert(isObject(a->_leftHandObject));
	auto *left = GameObject::objectAddress(a->_leftHandObject);
	const ObjectID actor = a->thisID();
	return !isTwoHanded(actor) && !left->proto()->isTwoHanded(actor);
}

/* ==================================================================== *
   BludgeoningWeaponProto
 * ==================================================================== */

//-----------------------------------------------------------------------
//	Get the value of the wielder's skill which applies to this weapon

uint8 BludgeoningWeaponProto::getSkillValue(ObjectID enactor) {
	assert(isActor(enactor));

	Actor *a;
	ActorAttributes *effStats;

	a = (Actor *)GameObject::objectAddress(enactor);
	effStats = a->getStats();

	return effStats->getSkillLevel(kSkillIDBludgeon);
}

// ------------------------------------------------------------------------
//	Cause the user's associated skill to grow

static void advanceMeleeSkill(ObjectID enactor, uint8 points, ActorSkillID skill) {
	assert(isActor(enactor));

	PlayerActorID playerID;
	if (!actorIDToPlayerID(enactor, playerID))
		return;

	PlayerActor *player = getPlayerActorAddress(playerID);
	player->skillAdvance(skill, points);
	if (g_vm->_rnd->getRandomNumber(1))
		player->skillAdvance(kSkillIDBrawn, points);
}

void BludgeoningWeaponProto::applySkillGrowth(ObjectID enactor, uint8 points) {
	advanceMeleeSkill(enactor, points, kSkillIDBludgeon);
}

/* ==================================================================== *
   SlashingWeaponProto
 * ==================================================================== */

//-----------------------------------------------------------------------
//	Get the value of the wielder's skill which applies to this weapon

uint8 SlashingWeaponProto::getSkillValue(ObjectID enactor) {
	assert(isActor(enactor));

	Actor *a;
	ActorAttributes *effStats;

	a = (Actor *)GameObject::objectAddress(enactor);
	effStats = a->getStats();

	return effStats->getSkillLevel(kSkillIDSwordcraft);
}

// ------------------------------------------------------------------------
//	Cause the user's associated skill to grow

void SlashingWeaponProto::applySkillGrowth(ObjectID enactor, uint8 points) {
	advanceMeleeSkill(enactor, points, kSkillIDSwordcraft);
}

/* ==================================================================== *
   BowProto
 * ==================================================================== */

bool BowProto::useAction(ObjectID dObj, ObjectID enactor) {
	assert(isObject(dObj));
	assert(isActor(enactor));

	GameObject *dObjPtr = GameObject::objectAddress(dObj);
	Actor *a = (Actor *)GameObject::objectAddress(enactor);

	if (enactor != dObjPtr->IDParent())
		return false;

	//  If this object is in the enactor's left hand remove it else
	//  place it into his left hand
	if (a->_leftHandObject == dObj)
		a->holdInLeftHand(Nothing);
	else {
		a->holdInRightHand(Nothing);
		a->holdInLeftHand(dObj);
	}

	return true;
}

//  Bows are two handed
bool BowProto::isTwoHanded(ObjectID) { return true; }

//  Initiate the bow firing motion
void BowProto::initiateAttack(ObjectID attacker, ObjectID target) {
	assert(isActor(attacker));
	assert(isObject(target) || isActor(target));

	Actor *attackerPtr = (Actor *)GameObject::objectAddress(attacker);
	GameObject *targetPtr = GameObject::objectAddress(target);

	MotionTask::fireBow(*attackerPtr, *targetPtr);
}

//  Grab an arrow from the actor's inventory
static bool earlierInventorySlot(const TilePoint &slot, const TilePoint &best) {
	if (slot.u != best.u)
		return slot.u < best.u;
	return slot.v < best.v;
}

GameObject *BowProto::getProjectile(ObjectID weapon, ObjectID enactor) {
	assert(isObject(weapon));
	assert(isActor(enactor));

	GameObject *obj = nullptr, *arrow = nullptr;
	Actor *a = (Actor *)GameObject::objectAddress(enactor);
	TilePoint bestSlot(maxint16, maxint16, 0);
	ContainerIterator iter(a);

	while (iter.next(&obj) != Nothing) {
		if (obj->proto()->classType != protoClassArrow)
			continue;

		const TilePoint slot = obj->getLocation();
		if (earlierInventorySlot(slot, bestSlot)) {
			bestSlot = slot;
			arrow = obj;
		}
	}

	return arrow;
}

//-----------------------------------------------------------------------
//	Determine if the specified object's 'use' slot is available within the
//	specified actor

bool BowProto::useSlotAvailable(GameObject *obj, Actor *a) {
	assert(isObject(obj) && obj->proto() == this);
	assert(isActor(a));

	return a->_leftHandObject == Nothing && a->_rightHandObject == Nothing;
}

//-----------------------------------------------------------------------
//	Rate this weapon's goodness for a specified attack situation

uint8 BowProto::weaponRating(ObjectID weaponID_, ObjectID wielderID, ObjectID targetID) {
	assert(isActor(wielderID));
	assert(isObject(targetID) || isActor(targetID));

	if (getProjectile(weaponID_, wielderID) == nullptr)
		return 0;

	Actor *wielder = (Actor *)GameObject::objectAddress(wielderID);

	//  If the wielder is on screen yet does not have the attack frames
	//  for this weapon then this weapon is useless
	if (wielder->_appearance != nullptr &&
		!wielder->isActionAvailable(fightStanceAction(wielderID)))
		return 0;

	GameObject *target = GameObject::objectAddress(targetID);
	int16 dist = (target->getLocation() - wielder->getLocation()).quickHDistance();
	uint8 rating = 0;

	if (dist < maximumRange && !wielder->inReach(target->getLocation()))
		rating += kInRangeRatingBonus;
	rating += wielder->getStats()->getSkillLevel(kSkillIDArchery);

	return rating;
}

// ------------------------------------------------------------------------
//	Return the fight stance approriate to this weapon

int16 BowProto::fightStanceAction(ObjectID actor) { return kActionFireBow; }

/* ==================================================================== *
   WeaponWandProto
 * ==================================================================== */

bool WeaponWandProto::useAction(ObjectID dObj, ObjectID enactor) {
	assert(isObject(dObj));
	assert(isActor(enactor));

	GameObject *dObjPtr = GameObject::objectAddress(dObj);
	Actor *a = (Actor *)GameObject::objectAddress(enactor);

	if (enactor != dObjPtr->IDParent())
		return false;

	//  If this object is in the enactor's left hand remove it else
	//  place it into his left hand
	if (a->_leftHandObject == dObj)
		a->holdInLeftHand(Nothing);
	else {
		a->holdInRightHand(Nothing);
		a->holdInLeftHand(dObj);
	}

	return true;
}

//  Wands are two handed
bool WeaponWandProto::isTwoHanded(ObjectID) { return true; }

//  Initiate the use wand motion
void WeaponWandProto::initiateAttack(ObjectID attacker, ObjectID target) {
	assert(isActor(attacker));
	assert(isObject(target) || isActor(target));

	Actor *attackerPtr = (Actor *)GameObject::objectAddress(attacker);
	GameObject *targetPtr = GameObject::objectAddress(target);

	MotionTask::useWand(*attackerPtr, *targetPtr);
}

//-----------------------------------------------------------------------
//	Determine if the specified object's 'use' slot is available within the
//	specified actor

bool WeaponWandProto::useSlotAvailable(GameObject *obj, Actor *a) {
	assert(isObject(obj) && obj->proto() == this);
	assert(isActor(a));

	return a->_leftHandObject == Nothing && a->_rightHandObject == Nothing;
}

//-----------------------------------------------------------------------
//	Rate this weapon's goodness for a specified attack situation

static bool hasWandSpellCharge(GameObject &weapon, ObjectID spell) {
	auto *prototype = static_cast<SkillProto *>(GameObject::protoAddress(spell));
	SpellStuff &spellInfo = spellBook[prototype->getSpellID()];
	return weapon.hasCharge(static_cast<ActorManaID>(spellInfo.getManaType()), spellInfo.getManaAmt());
}

uint8 WeaponWandProto::weaponRating(ObjectID weaponID_, ObjectID wielderID, ObjectID targetID) {
	assert(isObject(weaponID_) || isActor(weaponID_));
	assert(isActor(wielderID));
	assert(isObject(targetID) || isActor(targetID));

	Actor *wielder = (Actor *)GameObject::objectAddress(wielderID);

	//  If the wielder is on screen yet does not have the attack frames
	//  for this weapon then this weapon is useless
	if (wielder->_appearance != nullptr &&
		!wielder->isActionAvailable(fightStanceAction(wielderID)))
		return 0;

	GameObject *weapon = GameObject::objectAddress(weaponID_),
			   *target = GameObject::objectAddress(targetID);
	int16 dist = (target->getLocation() - wielder->getLocation()).quickHDistance();
	uint8 rating = 0;

	const ObjectID spell = weapon->IDChild();
	if (spell == Nothing || !hasWandSpellCharge(*weapon, spell))
		return 0;

	if (dist < maximumRange && !wielder->inReach(target->getLocation()))
		rating += kInRangeRatingBonus;
	rating += wielder->getStats()->getSkillLevel(kSkillIDSpellcraft);

	return rating;
}

// ------------------------------------------------------------------------
//	Return the fight stance approriate to this weapon

int16 WeaponWandProto::fightStanceAction(ObjectID actor) { return kActionUseWand; }

/* ==================================================================== *
   ProjectileProto class
 * ==================================================================== */

//-----------------------------------------------------------------------
//	return the address of the sprite when held in hand

Sprite *ProjectileProto::getOrientedSprite(GameObject *, int16) { return nullptr; }

//-----------------------------------------------------------------------
//	Returns true if object in continuous use.

bool ProjectileProto::isObjectBeingUsed(GameObject *) { return false; }

//-----------------------------------------------------------------------
//	Rate this weapon's goodness for a specified attack situation

uint8 ProjectileProto::weaponRating(ObjectID weaponID_, ObjectID wielderID, ObjectID targetID) {
	//  Projectiles are worthless as far as wieldable weapons
	return 0;
}

//  Projectiles are missiles
bool ProjectileProto::isMissile() { return true; }

/* ==================================================================== *
   ArrowProto class
 * ==================================================================== */

bool ArrowProto::useOnAction(ObjectID dObj, ObjectID enactor, ObjectID item) {
	//  Reuse the MeleeWeaponProto's useOnAction() function.
	return ((MeleeWeaponProto *)this)->MeleeWeaponProto::useOnAction(dObj, enactor, item);
}

bool ArrowProto::strikeAction(ObjectID dObj, ObjectID enactor, ObjectID item) {
	assert(isObject(dObj));
	assert(isActor(enactor));
	assert(isObject(item) || isActor(item));

	Actor *a = (Actor *)GameObject::objectAddress(enactor);
	GameObject *itemPtr = GameObject::objectAddress(item);

	return itemPtr->acceptStrike(enactor, dObj, a->getStats()->getSkillLevel(kSkillIDArchery));
}

bool ArrowProto::damageAction(ObjectID dObj, ObjectID enactor, ObjectID target) {
	assert(isObject(dObj));
	assert(isActor(enactor));
	assert(isObject(target) || isActor(target));

	Actor *a = (Actor *)GameObject::objectAddress(enactor);
	ActorAttributes *effStats = a->getStats();
	WeaponStuff *ws = &getWeapon(getWeaponID());
	GameObject *targetPtr = GameObject::objectAddress(target);
	uint8 damageSoundID;
	Location al = Location(a->getLocation(), a->IDParent());

	damageSoundID = targetPtr->proto()->getDamageSound(objectSoundFXTable[soundFXClass]);

	if (damageSoundID != 0)
		makeCombatSound(damageSoundID, al);

	ws->implement(a, GameObject::objectAddress(target), GameObject::objectAddress(dObj),
				  effStats->getSkillLevel(kSkillIDBrawn));

	return true;
}

// ------------------------------------------------------------------------
//	Cause the user's associated skill to grow

void ArrowProto::applySkillGrowth(ObjectID enactor, uint8 points) {
	assert(isActor(enactor));

	PlayerActorID playerID;

	if (actorIDToPlayerID(enactor, playerID)) {
		PlayerActor *player = getPlayerActorAddress(playerID);

		player->skillAdvance(kSkillIDArchery, points);

		if (g_vm->_rnd->getRandomNumber(1))
			player->skillAdvance(kSkillIDBrawn, points);
	}
}

/* ==================================================================== *
   ArmorProto class
 * ==================================================================== */

uint16 ArmorProto::containmentSet() {
	return InventoryProto::containmentSet() | kIsWearable | kIsArmor;
}

//  Compute how much damage this defensive object will absorb
uint8 ArmorProto::adjustDamage(uint8 damage) {
	//  Apply damage divider
	if (damageDivider != 0)
		damage /= damageDivider;

	//  Apply damage absorption
	if (damageAbsorbtion < damage)
		damage -= damageAbsorbtion;
	else
		damage = 0;

	return damage;
}

//-----------------------------------------------------------------------
//	Returns true if object in continuous use.

bool ArmorProto::isObjectBeingUsed(GameObject *obj) {
	ObjectID aID = obj->possessor();

	if (aID != Nothing) {
		Actor *a = (Actor *)GameObject::objectAddress(aID);
		ObjectID id = obj->thisID();

		for (int i = 0; i < ARMOR_COUNT; i++) {
			if (a->_armorObjects[i] == id)
				return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------
//	Determine if the specified object's 'use' slot is available within the
//	specified actor

bool ArmorProto::useSlotAvailable(GameObject *obj, Actor *a) {
	assert(isObject(obj) || obj->proto() == this);
	assert(isActor(a));

	return a->_armorObjects[whereWearable] == Nothing;
}

//-----------------------------------------------------------------------
//	"Wear" a piece of armor.

bool ArmorProto::useAction(ObjectID dObj, ObjectID enactor) {
	assert(isObject(dObj));
	assert(isActor(enactor));

	Actor *a = (Actor *)GameObject::objectAddress(enactor);
	GameObject *obj = GameObject::objectAddress(dObj);

	assert(obj->proto() == this);

	if (enactor != obj->IDParent())
		return false;

	int16 slot = whereWearable;

	if (a->_armorObjects[slot] == dObj)
		a->wear(Nothing, slot);
	else
		a->wear(dObj, slot);

	g_vm->_cnm->setUpdate(obj->IDParent());

	return true;
}

/* ==================================================================== *
   ShieldProto class
 * ==================================================================== */

uint16 ShieldProto::containmentSet() {
	return InventoryProto::containmentSet() | kIsWearable | kIsArmor;
}

//  Place shield into left hand
bool ShieldProto::useAction(ObjectID dObj, ObjectID enactor) {
	assert(isObject(dObj));
	assert(isActor(enactor));

	GameObject *dObjPtr = GameObject::objectAddress(dObj);
	Actor *a = (Actor *)GameObject::objectAddress(enactor);

	if (enactor != dObjPtr->IDParent())
		return false;

	if (a->_rightHandObject != Nothing) {
		assert(isObject(a->_rightHandObject));
		GameObject *rightHandObjectPtr = GameObject::objectAddress(a->_rightHandObject);

		if (rightHandObjectPtr->proto()->isTwoHanded(enactor))
			return false;
	}

	a->holdInLeftHand(dObj != a->_leftHandObject ? dObj : Nothing);

	return true;
}

bool ShieldProto::acceptDamageAction(ObjectID, ObjectID, int8, effectDamageTypes dType, int8, uint8,
									 int8) {
	return true;
}

Sprite *ShieldProto::getOrientedSprite(GameObject *obj, int16 offset) {
	return weaponSprites[heldSpriteBase]->sprite(offset);
}

//  Initiate a shield parrying motion
void ShieldProto::initiateDefense(ObjectID defensiveObj, ObjectID defender, ObjectID attacker) {
	assert(isObject(defensiveObj));
	assert(isActor(defender));
	assert(isActor(attacker));

	GameObject *shield = GameObject::objectAddress(defensiveObj);
	Actor *defenderPtr = (Actor *)GameObject::objectAddress(defender),
		  *attackerPtr = (Actor *)GameObject::objectAddress(attacker);

	MotionTask::shieldParry(*defenderPtr, *shield, *attackerPtr);
}

//  Shields can block an attack
bool ShieldProto::canBlock() { return true; }

//  Return a mask of bits indicating the directions relative to the
//  wielders facing in which this object can defend
uint8 ShieldProto::defenseDirMask() { return (1 << kDirUp) | (1 << kDirUpLeft); }

//-----------------------------------------------------------------------
//	Returns true if object in continuous use.

bool ShieldProto::isObjectBeingUsed(GameObject *obj) {
	ObjectID wielder = obj->possessor();

	if (wielder != Nothing) {
		Actor *a = (Actor *)GameObject::objectAddress(wielder);

		if (a->_rightHandObject == obj->thisID() || a->_leftHandObject == obj->thisID())
			return true;
	}
	return false;
}

//-----------------------------------------------------------------------
//	Determine if the specified object's 'use' slot is available within the
//	specified actor

bool ShieldProto::useSlotAvailable(GameObject *obj, Actor *a) {
	assert(isObject(obj) || obj->proto() == this);
	assert(isActor(a));

	if (a->_leftHandObject == Nothing) {
		if (a->_rightHandObject != Nothing) {
			assert(isObject(a->_rightHandObject));

			GameObject *rightHandObjectPtr;

			rightHandObjectPtr = GameObject::objectAddress(a->_rightHandObject);
			return !rightHandObjectPtr->proto()->isTwoHanded(a->thisID());
		}

		return true;
	}

	return false;
}

//-----------------------------------------------------------------------
//	Get the value of the user's skill which applies to this object

uint8 ShieldProto::getSkillValue(ObjectID enactor) {
	assert(isActor(enactor));

	Actor *a;
	ActorAttributes *effStats;

	a = (Actor *)GameObject::objectAddress(enactor);
	effStats = a->getStats();

	return effStats->getSkillLevel(kSkillIDShieldcraft);
}

// ------------------------------------------------------------------------
//	Cause the user's associated skill to grow

void ShieldProto::applySkillGrowth(ObjectID enactor, uint8 points) {
	assert(isActor(enactor));

	PlayerActorID playerID;

	if (actorIDToPlayerID(enactor, playerID)) {
		PlayerActor *player = getPlayerActorAddress(playerID);

		player->skillAdvance(kSkillIDShieldcraft, points);

		if (g_vm->_rnd->getRandomNumber(1))
			player->skillAdvance(kSkillIDBrawn, points);
	}
}

// ------------------------------------------------------------------------
//	Given an object sound effect record, which sound should be made
//	when this object is damaged

uint8 ShieldProto::getDamageSound(const ObjectSoundFXs &soundFXs) {
	return soundFXs.soundFXParried;
}

} // namespace Saga2
