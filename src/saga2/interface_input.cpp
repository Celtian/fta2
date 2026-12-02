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
#include "saga2/interface_effects.h"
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
extern ReadyContainerView *TrioCviews[kNumViews];
extern ReadyContainerView *indivCviewTop, *indivCviewBot;
extern gPanelList *trioControls, *indivControls;
extern gPanelList *playControls;
extern const uint32 imageGroupID;
extern gPanelList *tileControls;
extern BackWindow *mainWindow;
extern uint8 fixedColors[16];

static void dropOnPortrait(GameObject *mouseObject, uint16 panID) {
	PlayerActor *pa = getPlayerActorAddress(translatePanID(panID));
	Actor *centerActorPtr = getCenterActor();

	//  we dropped the object onto another object
	if (g_vm->_mouseInfo->getDoable()) {
		int16 intent = g_vm->_mouseInfo->getIntent();

		g_vm->_mouseInfo->replaceObject();
		if (intent == GrabInfo::kIntUse) {
			//  If we are using an intangible object (spell) then consider
			//  the owner of the spell to be the center actor for the rest
			//  of this action.
			if (mouseObject->proto()->containmentSet() & ProtoObj::kIsIntangible) {
				ObjectID possessor = mouseObject->possessor();

				if (possessor != Nothing) {
					centerActorPtr = (Actor *)GameObject::objectAddress(possessor);
				}
			}

			MotionTask::useObjectOnObject(*centerActorPtr, *mouseObject, *pa->getActor());
		} else if (intent == GrabInfo::kIntDrop) {
			MotionTask::dropObjectOnObject(*centerActorPtr, *mouseObject, *pa->getActor(),
										   g_vm->_mouseInfo->getMoveCount());
		}

		//				( ( gGenericControl * )ev.panel )->disableDblClick();
		//  clickActionDone = true;
	} else if (g_vm->_mouseInfo->getIntent() == GrabInfo::kIntUse) {
		g_vm->_mouseInfo->replaceObject();
		//				clickActionDone = true;
	}
}

static void showPortraitStatus(uint16 panID) {
	constexpr int bufSize = 80, stateBufSize = 60;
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

APPFUNC(cmdPortrait) {
	const int bufSize = 80;
	const int stateBufSize = 60;

	uint16 panID = ev.panel->_id;
	GameObject *mouseObject = g_vm->_mouseInfo->getObject(); // object being dragged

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
				PlayerActor *pa = getPlayerActorAddress(translatePanID(panID));
				Actor *targetActor = pa->getActor(), *enactor = getCenterActor();

				g_vm->_mouseInfo->setText(nullptr);

				if ((enactor->getLocation() - targetActor->getLocation()).quickHDistance() > 96) {
					g_vm->_mouseInfo->setDoable(false);
				} else {
					g_vm->_mouseInfo->setDoable(true);
				}
			} else {

				showPortraitStatus(panID);
			}
		}
		break;

	default:
		break;
	}
}

void toggleAgression(PlayerActorID bro, bool all) {
	int16 wasAggressive = isAggressive(bro);

	if (all) {
		for (int i = 0; i < kPlayerActors; i++)
			setAggression(i, !wasAggressive);
	} else
		setAggression(bro, !wasAggressive);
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
			g_vm->_mouseInfo->setText(isAggressive(transBroID) ? ON_AGRESS : OFF_AGRESS);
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
			char buf[128];

			if (gai->_attr.damageAbsorbtion == 0 && gai->_attr.defenseBonus == 0) {
				g_vm->_mouseInfo->setText(NO_ARMOR);
			} else {
				Native::sprintf_s(buf, DESC_ARMOR, gai->_attr.damageAbsorbtion,
								  gai->_attr.damageDivider, gai->_attr.defenseBonus);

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
		else
			setCenterBrother(transBroID);
	}
	if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kEnter) {
			// set the text in the cursor
			g_vm->_mouseInfo->setText(getCenterActorPlayerID() == transBroID ? ON_CENTER
																			 : OFF_CENTER);
		} else if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
		}
	}
}

void toggleBanding(PlayerActorID bro, bool all) {
	int16 wasBanded = isBanded(bro);

	if (all) {
		for (int i = 0; i < kPlayerActors; i++)
			setBanded(i, !wasBanded);
	} else
		setBanded(bro, !wasBanded);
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
			g_vm->_mouseInfo->setText(isBanded(transBroID) ? ON_BANDED : OFF_BANDED);
		} else if (ev.value == GfxCompImage::kLeave) {
			g_vm->_mouseInfo->setText(nullptr);
		}
	}
}

APPFUNC(cmdOptions) {
	if (ev.eventType == kEventNewValue) {
		OptionsDialog();
		// openOptionsPanel();
	} else if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kEnter)
			g_vm->_mouseInfo->setText(OPTIONS_PANEL);
		else if (ev.value == GfxCompImage::kLeave)
			g_vm->_mouseInfo->setText(nullptr);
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

		uint16 panID = ev.panel->_id;

		if (ev.value == GfxCompImage::kEnter) {
			showPortraitStatus(panID);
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
	gWindow *win = nullptr;
	GameObject *_containerObject = nullptr;

	if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kEnter) {
			const int bufSize = 40;
			int curWeight;
			uint16 baseWeight;
			char buf[bufSize];

			win = ev.panel->getWindow(); // get the window pointer

			assert(win);

			// is it something other than the brother's indicators?
			if (ev.panel->_id > 1) {
				_containerObject = (GameObject *)win->_userData;
			} else {
				_containerObject =
					(GameObject *)g_vm->_playerList[getCenterActorPlayerID()]->getActor();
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
	gWindow *win = nullptr;
	GameObject *_containerObject = nullptr;

	if (ev.eventType == kEventMouseMove) {
		if (ev.value == GfxCompImage::kEnter) {
			const int bufSize = 40;
			uint16 baseBulk = 100;
			char buf[bufSize];
			int curBulk;

			win = ev.panel->getWindow(); // get the window pointer

			assert(win);

			// is it something other than the brother's indicators?
			if (ev.panel->_id > 1) {
				_containerObject = (GameObject *)win->_userData;
			} else {
				_containerObject =
					(GameObject *)g_vm->_playerList[getCenterActorPlayerID()]->getActor();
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
			const int BUF_SIZE = 64;
			char textBuffer[BUF_SIZE];
			int manaType = -1;
			int numManaRegions = ManaIndicator->getNumManaRegions();
			int i;
			int curMana = 0, baseMana = 0;
			PlayerActor *player = g_vm->_playerList[getCenterActorPlayerID()];
			ActorAttributes *stats = player->getEffStats();
			ActorAttributes baseStatsRef = player->getBaseStats();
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
				curMana = stats->mana(clamp(0, manaType, numManaRegions));
				baseMana = baseStatsRef.mana(clamp(0, manaType, numManaRegions));
			}

			const char *(*labels[])() = {+[] { return RED_MANA; },	 +[] { return ORANGE_MANA; },
										 +[] { return YELLOW_MANA; }, +[] { return GREEN_MANA; },
										 +[] { return BLUE_MANA; },	+[] { return VIOLET_MANA; }};
			if (manaType == -1) {
				textBuffer[0] = textBuffer[1] = 0;
			} else if (manaType >= 0 && manaType < 6) {
				Native::sprintf_s(textBuffer, "%s %d/%d", labels[manaType](), curMana, baseMana);
			} else {
				assert(false);
			}

			// set the text in the cursor
			g_vm->_mouseInfo->setText(textBuffer);
		} else
			g_vm->_mouseInfo->setText(nullptr);
	}
}

} // namespace Saga2
