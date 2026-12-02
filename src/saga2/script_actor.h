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

#pragma once
#include "platform/runtime.h"
namespace Saga2 {
int16 scriptActorGetScratchVar(int16 *args);
int16 scriptActorSetScratchVar(int16 *args);
int16 scriptActorGetDisposition(int16 *args);
int16 scriptActorSetDisposition(int16 *args);
int16 scriptActorGetSkill(int16 *args);
int16 scriptActorSetSkill(int16 *args);
int16 scriptActorGetBaseSkill(int16 *args);
int16 scriptActorSetBaseSkill(int16 *args);
int16 scriptActorGetVitality(int16 *);
int16 scriptActorSetVitality(int16 *args);
int16 scriptActorGetBaseVitality(int16 *);
int16 scriptActorSetBaseVitality(int16 *args);
int16 scriptActorGetMana(int16 *args);
int16 scriptActorSetMana(int16 *args);
int16 scriptActorGetBaseMana(int16 *args);
int16 scriptActorSetBaseMana(int16 *args);
int16 scriptActorGetSchedule(int16 *args);
int16 scriptActorSetSchedule(int16 *args);
int16 scriptActorLobotomize(int16 *args);
int16 scriptActorDelobotomize(int16 *args);
int16 scriptActorIsActionAvailable(int16 *args);
int16 scriptActorSetAction(int16 *args);
int16 scriptActorAnimationFrames(int16 *args);
int16 scriptActorNextAnimationFrame(int16 *args);
int16 scriptActorFace(int16 *args);
int16 scriptActorFaceTowards(int16 *args);
int16 scriptActorTurn(int16 *args);
int16 scriptActorTurnTowards(int16 *args);
int16 scriptActorWalk(int16 *args);
int16 scriptActorAssignPatrolRoute(int16 *args);
int16 scriptActorAssignPartialPatrolRoute(int16 *args);
int16 scriptActorAssignBeNearLocation(int16 *args);
int16 scriptActorAssignBeNearActor(int16 *args);
int16 scriptActorAssignKillActor(int16 *args);
int16 scriptActorAssignTetheredWander(int16 *args);
int16 scriptActorAssignAttend(int16 *args);
int16 scriptActorRemoveAssignment(int16 *args);
int16 scriptActorBandWith(int16 *args);
int16 scriptActorDisband(int16 *);
int16 scriptActorGetLeader(int16 *);
int16 scriptActorNumFollowers(int16 *);
int16 scriptActorGetFollower(int16 *args);
int16 scriptActorUseKnowledge(int16 *);
int16 scriptActorAddKnowledge(int16 *args);
int16 scriptActorDeleteKnowledge(int16 *args);
int16 scriptActorAddMissionKnowledge(int16 *args);
int16 scriptActorDeleteMissionKnowledge(int16 *args);
int16 scriptActorDeductPayment(int16 *args);
int16 scriptActorCountPayment(int16 *args);
int16 scriptActorAcceptHealing(int16 *args);
int16 scriptActorAcceptDamage(int16 *args);
int16 scriptActorImNotQuiteDead(int16 *args);
} // namespace Saga2
