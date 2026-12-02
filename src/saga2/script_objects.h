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

#pragma once
#include "saga2/script.h"

namespace Saga2 {
inline char *STRING(int strNum) { return (char *)thisThread->strAddress(strNum); }
int stringf(char *buffer, long maxlen, int formatStr, int16 *args,
			Native::Language language = Native::Language::English);

int16 scriptGameObjectThisID(int16 *args);
int16 scriptGameObjectRecharge(int16 *args);
int16 scriptGameObjectGetChargeType(int16 *args);
int16 scriptActorMove(int16 *args);
int16 scriptActorMoveRel(int16 *args);
int16 scriptActorTransfer(int16 *args);
int16 scriptMoveRandom(int16 *args);
int16 scriptActorGetName(int16 *);
int16 scriptActorSetName(int16 *args);
int16 scriptActorGetProto(int16 *);
int16 scriptActorSetProto(int16 *args);
int16 scriptActorGetProtoClass(int16 *);
int16 scriptActorGetScript(int16 *);
int16 scriptActorSetScript(int16 *args);
int16 scriptGameObjectUse(int16 *args);
int16 scriptGameObjectUseOn(int16 *args);
int16 scriptGameObjectUseOnTAI(int16 *args);
int16 scriptGameObjectDrop(int16 *args);
int16 scriptGameObjectDropOn(int16 *args);
int16 scriptGameObjectDropMergeableOn(int16 *args);
int16 scriptGameObjectDropOnTAI(int16 *args);
int16 scriptActorSay(int16 *args);
int16 scriptActorSayText(int16 *args);
int16 scriptActorObjectType(int16 *);
int16 scriptActorCopyObject(int16 *);
int16 scriptGameObjectIsActivated(int16 *args);
int16 scriptActorGetOpen(int16 *);
int16 scriptActorGetLocked(int16 *);
int16 scriptActorGetImportant(int16 *);
int16 scriptActorGetScavengable(int16 *);
int16 scriptActorSetOpen(int16 *args);
int16 scriptActorSetLocked(int16 *args);
int16 scriptActorSetImportant(int16 *args);
int16 scriptActorSetScavengable(int16 *args);
int16 scriptGameObjectAddTimer(int16 *args);
int16 scriptGameObjectAddStdTimer(int16 *args);
int16 scriptGameObjectRemoveTimer(int16 *args);
int16 scriptGameObjectRemoveAllTimers(int16 *args);
int16 scriptGameObjectAddProtaganistSensor(int16 *args);
int16 scriptGameObjectAddSpecificActorSensor(int16 *args);
int16 scriptGameObjectAddSpecificObjectSensor(int16 *args);
int16 scriptGameObjectAddActorPropertySensor(int16 *args);
int16 scriptGameObjectAddObjectPropertySensor(int16 *args);
int16 scriptGameObjectAddEventSensor(int16 *args);
int16 scriptGameObjectRemoveSensor(int16 *args);
int16 scriptGameObjectRemoveAllSensors(int16 *args);
int16 scriptGameObjectCanSenseProtaganist(int16 *args);
int16 scriptGameObjectCanSenseSpecificActor(int16 *args);
int16 scriptGameObjectCanSenseSpecificObject(int16 *args);
int16 scriptGameObjectCanSenseActorProperty(int16 *args);
int16 scriptGameObjectCanSenseObjectProperty(int16 *args);
int16 scriptGameObjectGetActualScript(int16 *);
int16 scriptGameObjectGetProtoScript(int16 *);
int16 scriptGameObjectGetMass(int16 *);
int16 scriptGameObjectSetMass(int16 *args);
int16 scriptGameObjectGetExtra(int16 *);
int16 scriptGameObjectSetExtra(int16 *args);
int16 scriptGameObjectDeepCopy(int16 *args);
int16 scriptGameObjectAddEnchantment(int16 *args);
int16 scriptGameObjectRemoveEnchantment(int16 *args);
int16 scriptGameObjectFindEnchantment(int16 *args);
int16 scriptGameObjectInUse(int16 *);
} // namespace Saga2
