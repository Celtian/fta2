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

#include "saga2/interface_effects.h"

namespace Saga2 {
const char *enchantmentNames[] = {"Invisible",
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

								  nullptr};

void gArmorIndicator::setValue(PlayerActorID brotherID) {
	Actor *bro = g_vm->_playerList[brotherID]->getActor();
	bro->totalArmorAttributes(_attr);
	invalidate();
}

// getCurrentCompImage() is virtual function that should return
// the current image to be displayed (to be used across all sub-classes)
void gArmorIndicator::drawClipped(gPort &port, const Point16 &offset, const Rect16 &r) {
	if (!_extent.overlap(r))
		return;

	SAVE_GPORT_STATE(port);

	// get the current image
	void *dispImage = getCurrentCompImage();

	// make sure the image is valid
	if (dispImage) {
		// will part of this be drawn on screen?
		if (_extent.overlap(r)) {
			char buf[8];

			// offset the image?
			Point16 pos(_extent.x - offset.x, _extent.y - offset.y);
			// draw the compressed image
			if (isGhosted()) {
				drawCompressedImageGhosted(port, pos, dispImage);
				return;
			} else
				drawCompressedImage(port, pos, dispImage);

			// draw the armor numebrs
			port.setFont(&Helv11Font);
			port.setColor(11); // set color to white
			port.setStyle(kTextStyleThickOutline);
			port.setOutlineColor(24); // set outline color to black
			port.setMode(kDrawModeMatte);

			if (_attr.damageAbsorbtion == 0 && _attr.defenseBonus == 0)
				Native::sprintf_s(buf, "-");
			else if (_attr.damageDivider > 1)
				Native::sprintf_s(buf, "%d/%d", _attr.damageAbsorbtion, _attr.damageDivider);
			else
				Native::sprintf_s(buf, "%d", _attr.damageAbsorbtion);

			port.drawTextInBox(buf, -1, Rect16(pos.x, pos.y, _extent.width, _extent.height),
							   kTextPosRight | kTextPosHigh, Point16(0, 2));

			if (_attr.damageAbsorbtion == 0 && _attr.defenseBonus == 0)
				Native::sprintf_s(buf, "-");
			else
				Native::sprintf_s(buf, "%d", _attr.defenseBonus);
			port.drawTextInBox(buf, -1, Rect16(pos.x, pos.y, _extent.width, _extent.height),
							   kTextPosRight | kTextPosLow, Point16(0, 2));
		}
	}
}

void gEnchantmentDisplay::drawClipped(gPort &port, const Point16 &offset, const Rect16 &r) {
	Point16 pos(_extent.x + _extent.width - 10, _extent.y + 1);

	pos += offset;

	if (!_extent.overlap(r))
		return;

	for (int i = 0; i < iconCount; i++) {
		if (_iconFlags[i]) {
			Sprite *sp = mentalSprites->sprite(i + 162);

			pos.x -= sp->size.x + 2;
			DrawSprite(port, pos, sp);
		}
	}
}

void gEnchantmentDisplay::pointerMove(gPanelMessage &msg) {
	if (msg._pointerLeave) {
		g_vm->_mouseInfo->setText(nullptr);
		return;
	}
	int16 x = _extent.width - 10;
	setMousePoll(true);
	setValue(getCenterActorPlayerID());
	for (int i = 0; i < iconCount; i++) {
		if (!_iconFlags[i])
			continue;
		Sprite *sp = mentalSprites->sprite(i + 162);
		x -= sp->size.x + 2;
		if (msg._pickPos.x < x)
			continue;
		char buf[128];
		if (_iconFlags[i] == 255)
			Native::sprintf_s(buf, "%s", Native::ui(enchantmentNames[i], true));
		else
			Native::sprintf_s(buf, "%s : %d", Native::ui(enchantmentNames[i], true), _iconFlags[i]);
		g_vm->_mouseInfo->setText(buf);
		return;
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
	Actor *a = g_vm->_playerList[pID]->getActor();
	uint8 newIconFlags[iconCount];
	EnchantmentIterator iter(a);
	ContainerIterator cIter(a);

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
		uint8 duration = obj->getHitPoints(); // get hitpoints of enchant

		recordEnchantmentIcon(newIconFlags, enchantmentID, duration);
	}

	while (cIter.next(&obj)) {
		ProtoObj *proto = obj->proto();
		uint16 cSet = proto->containmentSet();

		if ((cSet & (ProtoObj::kIsArmor | ProtoObj::kIsWeapon | ProtoObj::kIsWearable)) &&
			proto->isObjectBeingUsed(obj)) {
			recordEquipmentIcons(newIconFlags, *proto);
		}
	}

	//  Compute icon flags for resistances and immunities

	//  If icon flags changed, then redraw the control.

	if (memcmp(_iconFlags, newIconFlags, sizeof _iconFlags)) {
		memcpy(_iconFlags, newIconFlags, sizeof _iconFlags);
		invalidate();
	}
}

} // namespace Saga2
