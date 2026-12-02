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
 * aint32 with this program; if not, write to the Free Software
 *
 *
 * Based on the original sources
 *   Faery Tale II -- The Halls of the Dead
 *   (c) 1993-1996 The Wyrmkeep Entertainment Co.
 */

#include "saga2/saga2.h"
#include "saga2/cmisc.h"
#include "saga2/spelshow.h"
#include "saga2/script.h"
#include "saga2/actor.h"

namespace Saga2 {

const int16 absoluteMaximumVitality = 255;

extern void updateIndicators(); //  Kludge, put in intrface.h later (got to hurry)

// offensiveNotification gets 2 (Actor *) items
// att is performing an offensive act on def
#define offensiveNotification(att, def) ((def)->handleOffensiveAct(att))

// ------------------------------------------------------------------
// These are effects for specific spells

#ifdef __WATCOMC__
#pragma off(unreferenced);
#endif

void createSpellCallFrame(GameObject *go, SpellTarget *trg, scriptCallFrame &scf) {
	assert(go);
	assert(trg);
	scf.invokedObject = Nothing;
	scf.enactor = go->thisID();
	scf.directObject = Nothing;
	scf.directTAI = NoActiveItem;
	scf.coords = Nowhere;

	switch (trg->getType()) {
	case SpellTarget::kSpellTargetPoint:
	case SpellTarget::kSpellTargetObjectPoint:
		scf.value = 1;
		scf.coords = trg->getPoint();
		break;
	case SpellTarget::kSpellTargetObject:
		scf.value = 2;
		scf.directObject = trg->getObject()->thisID();
		break;
	case SpellTarget::kSpellTargetTAG:
		scf.value = 3;
		scf.directTAI = trg->getTAG()->thisID();
		break;
	case SpellTarget::kSpellTargetNone:
	default:
		scf.value = 0;
		break;
	}
}

SPECIALSPELL(CreateFireWisp) {
	scriptCallFrame scf;
	createSpellCallFrame(cst, trg, scf);
	runScript(resImports->EXP_spellEffect_CreateFireWisp, scf);
}

SPECIALSPELL(CreateWindWisp) {
	scriptCallFrame scf;
	createSpellCallFrame(cst, trg, scf);
	runScript(resImports->EXP_spellEffect_CreateWindWisp, scf);
}

SPECIALSPELL(CreateWraith) {
	scriptCallFrame scf;
	createSpellCallFrame(cst, trg, scf);
	runScript(resImports->EXP_spellEffect_CreateWraith, scf);
}

SPECIALSPELL(TeleportToShrine) {
	scriptCallFrame scf;
	createSpellCallFrame(cst, trg, scf);
	runScript(resImports->EXP_spellEffect_TeleportToShrine, scf);
}

SPECIALSPELL(TeleportToLocation) { cst->move(trg->getPoint()); }

SPECIALSPELL(Rejoin) {
	scriptCallFrame scf;
	createSpellCallFrame(cst, trg, scf);
	runScript(resImports->EXP_spellEffect_Rejoin, scf);
}

SPECIALSPELL(CreateWWisp) {
	scriptCallFrame scf;
	createSpellCallFrame(cst, trg, scf);
	runScript(resImports->EXP_spellEffect_CreateWindWisp, scf);
}

SPECIALSPELL(CreateFWisp) {
	scriptCallFrame scf;
	createSpellCallFrame(cst, trg, scf);
	runScript(resImports->EXP_spellEffect_CreateFireWisp, scf);
}

SPECIALSPELL(CreateFood) {
	scriptCallFrame scf;
	createSpellCallFrame(cst, trg, scf);
	runScript(resImports->EXP_spellEffect_CreateFood, scf);
}

SPECIALSPELL(Timequake) {
	scriptCallFrame scf;
	createSpellCallFrame(cst, trg, scf);
	runScript(resImports->EXP_spellEffect_Timequake, scf);
}

SPECIALSPELL(SagaSpellCall) {}

SPECIALSPELL(DeathSpell) {
	// can someone be angry at a wand?
	if (isActor(trg->getObject())) {
		if (isActor(cst)) {
			offensiveNotification((Actor *)cst, (Actor *)trg->getObject());
		} else {
			ObjectID pID = cst->possessor();
			if (pID != Nothing) {
				Actor *p = (Actor *)GameObject::objectAddress(pID);
				assert(isActor(p));
				offensiveNotification(p, (Actor *)trg->getObject());
			}
		}
		if (ProtoEnchantment::realSavingThrow((Actor *)(trg->getObject())))
			return;
		Actor *a = (Actor *)trg->getObject();
		if (!a->makeSavingThrow()) {
			a->acceptDamage(cst->thisID(), a->_effectiveStats.vitality, kDamageEnergy, 1, 2, 0);
			a->die();
		}
	}
}

SPECIALSPELL(Resurrect) {
#if 0
	if (isActor(trg->getObject())) {
		Actor *a = (Actor *) trg->getObject();
		if (a->isDead()) a->imNotQuiteDead();
	}
#else
	scriptCallFrame scf;
	createSpellCallFrame(cst, trg, scf);
	runScript(resImports->EXP_spellEffect_Timequake, scf);
#endif
}

SPECIALSPELL(DispellPoison) {
	if (isActor(trg->getObject())) {
		Actor *a = (Actor *)trg->getObject();
		DispelObjectEnchantment(a->thisID(), makeEnchantmentID(kActorPoisoned, true));
	}
}

SPECIALSPELL(DispellProtections) {
	if (!isActor(trg->getObject()))
		return;
	Actor *a = (Actor *)trg->getObject();
	GameObject *obj;
	ContainerIterator iter(a);

	if (isActor(cst)) {
		offensiveNotification((Actor *)cst, (Actor *)trg->getObject());
	} else {
		ObjectID pID = cst->possessor();
		if (pID != Nothing) {
			Actor *p = (Actor *)GameObject::objectAddress(pID);
			assert(isActor(p));
			offensiveNotification(p, (Actor *)trg->getObject());
		}
	}

	if (ProtoEnchantment::realSavingThrow((Actor *)(trg->getObject())))
		return;

	clearEnchantments(a);

	while (iter.next(&obj) != Nothing) {
		ProtoObj *proto = obj->proto();

		if (proto->containmentSet() & ProtoObj::kIsEnchantment) {
			uint16 enchantmentID = obj->getExtra();
			if (!isHarmful(enchantmentID)) {
				DispelObjectEnchantment(a->thisID(), enchantmentID);
			}
		}
	}
}

SPECIALSPELL(DispellCurses) {
	if (!isActor(trg->getObject()))
		return;
	Actor *a = (Actor *)trg->getObject();
	GameObject *obj;
	ContainerIterator iter(a);
	GameObject *ToBeDeleted = nullptr;

	clearEnchantments(a);

	while (iter.next(&obj) != Nothing) {
		ProtoObj *proto = obj->proto();

		if (!(proto->containmentSet() & ProtoObj::kIsEnchantment))
			continue;
		uint16 enchantmentID = obj->getExtra();
		if (!isHarmful(enchantmentID))
			continue;
		if (ToBeDeleted)
			ToBeDeleted->deleteObject();
		ToBeDeleted = obj;
	}
	if (ToBeDeleted)
		ToBeDeleted->deleteObject();

	a->evalEnchantments();
}

} // namespace Saga2
