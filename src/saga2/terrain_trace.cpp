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
#include "saga2/idtypes.h"
#include "saga2/tile.h"
#include "saga2/tileline.h"
#include "saga2/actor.h"

namespace Saga2 {
uint16 uMask[4] = {0x000F, 0x00F0, 0x0F00, 0xF000}, vMask[4] = {0x1111, 0x2222, 0x4444, 0x8888};

struct TerrainLineState {
	uint32 terrain = 0;
	TilePoint curSubTile, destSubTile, tilePt;
	int8 uStep, vStep;
	uint16 uDiff, vDiff, errorTerm = 0, subTileMask_ = 0;
	int16 tileStartZ, minZ, maxZ;
	int32 curZ, zStep;
	TilePoint prevPoint, tempPoint;
};

static bool crossTerrainTile(TerrainLineState &state, int16 mapNum, uint32 opaqueTerrain) {
	state.curSubTile.z = state.curZ >> 16;
	state.terrain |=
		tileTerrain(mapNum, state.tilePt, state.subTileMask_, state.minZ, state.maxZ + 1);
	return (state.terrain & opaqueTerrain) != 0;
}

static void debugTerrainPoint(TerrainLineState &state, bool warn) {
	if (!debugChannelSet(-1, kDebugTiles))
		return;
	state.tempPoint.u = state.curSubTile.u << kTileSubShift;
	state.tempPoint.v = state.curSubTile.v << kTileSubShift;
	state.tempPoint.z = state.curSubTile.z;
	TPLine(state.prevPoint, state.tempPoint);
	state.prevPoint = state.tempPoint;
	if (warn)
		warning("***************************");
}

static uint32 traceTerrainU(TerrainLineState &state, int16 mapNum, uint32 opaqueTerrain) {

	//  U difference is greater

	state.zStep /= state.uDiff;

	for (; state.curSubTile.u != state.destSubTile.u; state.curSubTile.u += state.uStep) {
		state.curZ += state.zStep;

		if ((state.curSubTile.u >> kTileSubShift) != state.tilePt.u) {
			if (crossTerrainTile(state, mapNum, opaqueTerrain))
				return state.terrain;

			state.tilePt.u = state.curSubTile.u >> kTileSubShift;
			state.tileStartZ = state.curSubTile.z;
			state.subTileMask_ = 0;
		}

		state.subTileMask_ |=
			(uMask[state.curSubTile.u & kSubTileMask] & vMask[state.curSubTile.v & kSubTileMask]);

		debugTerrainPoint(state, false);

		state.errorTerm += state.vDiff;
		if (state.errorTerm >= state.uDiff) {
			state.errorTerm -= state.uDiff;
			state.curSubTile.v += state.vStep;

			if ((state.curSubTile.v >> kTileSubShift) != state.tilePt.z) {
				if (crossTerrainTile(state, mapNum, opaqueTerrain))
					return state.terrain;

				state.tilePt.v = state.curSubTile.v >> kTileSubShift;
				state.tileStartZ = state.curSubTile.z;
				state.subTileMask_ = 0;
			}

			state.subTileMask_ |= (uMask[state.curSubTile.u & kSubTileMask] &
								   vMask[state.curSubTile.v & kSubTileMask]);

			debugTerrainPoint(state, true);
		}
	}
	return state.terrain;
}

static uint32 traceTerrainV(TerrainLineState &state, int16 mapNum, uint32 opaqueTerrain) {

	//  V difference is greater

	state.zStep /= state.vDiff;

	for (; state.curSubTile.v != state.destSubTile.v; state.curSubTile.v += state.vStep) {
		state.curZ += state.zStep;

		if ((state.curSubTile.v >> kTileSubShift) != state.tilePt.v) {
			if (crossTerrainTile(state, mapNum, opaqueTerrain))
				return state.terrain;

			state.tilePt.v = state.curSubTile.v >> kTileSubShift;
			state.tileStartZ = state.curSubTile.z;
			state.subTileMask_ = 0;
		}

		state.subTileMask_ |=
			(uMask[state.curSubTile.u & kSubTileMask] & vMask[state.curSubTile.v & kSubTileMask]);

		debugTerrainPoint(state, false);

		state.errorTerm += state.uDiff;
		if (state.errorTerm >= state.vDiff) {
			state.errorTerm -= state.vDiff;
			state.curSubTile.u += state.uStep;

			if ((state.curSubTile.u >> kTileSubShift) != state.tilePt.u) {
				if (crossTerrainTile(state, mapNum, opaqueTerrain))
					return state.terrain;

				state.tilePt.u = state.curSubTile.u >> kTileSubShift;
				state.tileStartZ = state.curSubTile.z;
				state.subTileMask_ = 0;
			}

			state.subTileMask_ |= (uMask[state.curSubTile.u & kSubTileMask] &
								   vMask[state.curSubTile.v & kSubTileMask]);

			debugTerrainPoint(state, false);
		}
	}

	return state.terrain;
}

uint32 lineTerrain(int16 mapNum, const TilePoint &from, const TilePoint &to, uint32 opaqueTerrain) {
	TerrainLineState state;
	state.prevPoint = from;
	auto &terrain = state.terrain;
	auto &curSubTile = state.curSubTile;
	auto &destSubTile = state.destSubTile;
	auto &tilePt = state.tilePt;
	auto &uStep = state.uStep;
	auto &vStep = state.vStep;
	auto &uDiff = state.uDiff;
	auto &vDiff = state.vDiff;
	auto &errorTerm = state.errorTerm;
	auto &subTileMask_ = state.subTileMask_;
	auto &tileStartZ = state.tileStartZ;
	auto &minZ = state.minZ;
	auto &maxZ = state.maxZ;
	auto &curZ = state.curZ;
	auto &zStep = state.zStep;
	auto &prevPoint = state.prevPoint;
	auto &tempPoint = state.tempPoint;

	//  Calculate starting subtile coordinates
	curSubTile.u = from.u >> kSubTileShift;
	curSubTile.v = from.v >> kSubTileShift;
	curSubTile.z = tileStartZ = from.z;

	//  Calculate destination subtil coordinates
	destSubTile.u = to.u >> kSubTileShift;
	destSubTile.v = to.v >> kSubTileShift;
	destSubTile.z = to.z;

	tilePt.u = curSubTile.u >> kTileSubShift;
	tilePt.v = curSubTile.v >> kTileSubShift;
	tilePt.z = 0;

	if (destSubTile.u > curSubTile.u) {
		uStep = 1;
		uDiff = destSubTile.u - curSubTile.u;
	} else {
		uStep = -1;
		uDiff = curSubTile.u - destSubTile.u;
	}

	if (destSubTile.v > curSubTile.v) {
		vStep = 1;
		vDiff = destSubTile.v - curSubTile.v;
	} else {
		vStep = -1;
		vDiff = curSubTile.v - destSubTile.v;
	}

	if (uDiff == 0 && vDiff == 0)
		return 0;

	curZ = (int32)curSubTile.z << 16;
	zStep = ((int32)(destSubTile.z - curSubTile.z) << 16);
	if (zStep > 0) {
		minZ = tileStartZ;
		maxZ = curSubTile.z;
	} else {
		minZ = curSubTile.z;
		maxZ = tileStartZ;
	}

	if (uDiff > vDiff)
		terrain = traceTerrainU(state, mapNum, opaqueTerrain);
	else
		terrain = traceTerrainV(state, mapNum, opaqueTerrain);
	if (terrain & opaqueTerrain)
		return terrain;

	curSubTile.z = curZ >> 16;

	terrain |= tileTerrain(mapNum, tilePt, subTileMask_, minZ, maxZ);

	return terrain;
}

} // namespace Saga2
