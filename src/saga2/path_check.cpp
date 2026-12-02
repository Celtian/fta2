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
#include "saga2/dispnode.h"
#include "saga2/tile.h"
#include "saga2/motion.h"
#include "saga2/player.h"
#include "saga2/cmisc.h"
#include "saga2/priqueue.h"

#include "saga2/path_terrain.h"

#include "saga2/path_nearby_internal.h"
namespace Saga2 {
bool checkPath(ObjectID worldID, uint8 height, const TilePoint &startingPt,
			   const TilePoint &destPt) {
	TilePoint startingCoords = startingPt, destCoords = destPt, startingTileCoords, destTileCoords;
	TilePoint _baseCoords, _baseTileCoords,
		_centerPt; // The current center coordinates
	int minTileRegU, minTileRegV, maxTileRegU, maxTileRegV, curTileRegU, curTileRegV;

	int16 _mapNum = GameWorld::IDtoMapNum(worldID);

	QueueItem qi;

	StandingTileInfo sti;

	startingTileCoords.u = startingCoords.u >> kTileUVShift;
	startingTileCoords.v = startingCoords.v >> kTileUVShift;
	startingTileCoords.z = 0;

	destTileCoords.u = destCoords.u >> kTileUVShift;
	destTileCoords.v = destCoords.v >> kTileUVShift;
	destTileCoords.z = 0;

	//  Quantize _destination coords to nearest tile center
	destCoords.u = (destTileCoords.u << kTileUVShift) + kTileUVSize / 2;
	destCoords.v = (destTileCoords.v << kTileUVShift) + kTileUVSize / 2;
	destCoords.z = tileSlopeHeight(destCoords, _mapNum, height);

	//  Determine if _destination is outside the search region
	if (destTileCoords.u < startingTileCoords.u - searchCenter ||
		destTileCoords.u >= startingTileCoords.u + searchCenter ||
		destTileCoords.v < startingTileCoords.v - searchCenter ||
		destTileCoords.v >= startingTileCoords.v + searchCenter)
		return false;

	//  Allocate the array of cells
	SimpleCellArray *cellArray1 = (SimpleCellArray *)malloc(sizeof(*cellArray1));
	if (cellArray1 == nullptr)
		return false;

	//  Calculate where search cells will be projected onto map
	_baseTileCoords.u = startingTileCoords.u - searchCenter;
	_baseTileCoords.v = startingTileCoords.v - searchCenter;
	_baseTileCoords.z = 0;

	_baseCoords.u = _baseTileCoords.u << kTileUVShift;
	_baseCoords.v = _baseTileCoords.v << kTileUVShift;
	_baseCoords.z = 0;

	//  Clear the search array and the queue
	memset(cellArray1, cellUnvisited, sizeof(*cellArray1));
	squeue->clear();

	//  Push the starting location in the center of the array.
	minTileRegU = (startingCoords.u - kTileUVSize / 2) >> kTileUVShift;
	minTileRegV = (startingCoords.v - kTileUVSize / 2) >> kTileUVShift;
	maxTileRegU = (startingCoords.u + kTileUVSize / 2 + kTileUVMask) >> kTileUVShift;
	maxTileRegV = (startingCoords.v + kTileUVSize / 2 + kTileUVMask) >> kTileUVShift;

	for (curTileRegU = minTileRegU; curTileRegU < maxTileRegU; curTileRegU++) {
		for (curTileRegV = minTileRegV; curTileRegV < maxTileRegV; curTileRegV++) {
			TilePoint quantizedCoords, offsetVector;
			int16 dist, zDist, cost;

			//  Quantize this tile position to the tile center
			quantizedCoords.u = (curTileRegU << kTileUVShift) + kTileUVSize / 2;
			quantizedCoords.v = (curTileRegV << kTileUVShift) + kTileUVSize / 2;
			quantizedCoords.z = startingCoords.z;
			quantizedCoords.z = tileSlopeHeight(quantizedCoords, _mapNum, height);

			//  If the height difference is too great skip this tile
			//  position
			if (ABS(quantizedCoords.z - startingCoords.z) > kMaxStepHeight)
				continue;

			//  Compute initial cost based upon the distance from the
			//  starting location
			offsetVector = quantizedCoords - startingCoords;
			dist = offsetVector.quickHDistance();
			zDist = ABS(offsetVector.z);
			cost = dist + zDist;

			//  Push this point
			spush(TilePoint(curTileRegU - _baseTileCoords.u, curTileRegV - _baseTileCoords.v,
							quantizedCoords.z),
				  cost + 1, 0);
		}
	}

	while (squeue->remove(qi)) {
		TilePoint centerTileCoords;
		StaticTilePoint *tDir;
		int16 centerDistFromDest;
		int dir;

		//  Calculate the coordinates of the center in tiles
		centerTileCoords.u = qi.u + _baseTileCoords.u;
		centerTileCoords.v = qi.v + _baseTileCoords.v;
		centerTileCoords.z = 0;

		_centerPt.u = (centerTileCoords.u << kTileUVShift) + kTileUVSize / 2;
		_centerPt.v = (centerTileCoords.v << kTileUVShift) + kTileUVSize / 2;
		_centerPt.z = qi.z;

		centerDistFromDest = (_centerPt - destCoords).quickHDistance();

		for (dir = kDirUpLeft; dir <= kDirUpRight; dir += 2) {
			uint32 terrain;
			uint8 *cell;
			TilePoint testPt, testTileCoords, fromSubPt, toSubPt;
			int16 testDistFromDest, deltaDistFromDest;
			int i;
			bool traversable = true;

			uint16 *moveMask = &sTerrainMasks[dir - 1];

			tDir = &tDirTable2[dir];

			testTileCoords.u = centerTileCoords.u + tDir->u;
			testTileCoords.v = centerTileCoords.v + tDir->v;
			testTileCoords.z = 0;

			cell = &(*cellArray1)[qi.u + tDir->u][qi.v + tDir->v];

			//  Only visit each cell once..
			if (*cell & cellVisited)
				continue;

			testPt = _centerPt + tDirTable3[dir];

			testDistFromDest = (testPt - destCoords).quickHDistance();
			deltaDistFromDest = testDistFromDest - centerDistFromDest;

			//  Get info about the terrain at that point
			terrain = tileTerrain(_mapNum, centerTileCoords, moveMask[0], _centerPt.z + 8,
								  _centerPt.z + height);

			//  Reject if we can't move
			if (terrain & (kTerrainImpassable | kTerrainRaised))
				continue;

			//  Get the height of the terrain at the new point
			testPt.z = tileSlopeHeight(testPt, _mapNum, height, &sti);

			fromSubPt = _centerPt;
			for (i = 0; i < kTileSubSize; i++) {
				int16 deltaZ;

				//  Next sub tile
				toSubPt = fromSubPt + tDirTable[dir];
				toSubPt.z = tileSlopeHeight(toSubPt, _mapNum, height);

				deltaZ = toSubPt.z - fromSubPt.z;

				//  If it's too high to step, then don't continue
				if (deltaZ > kMaxStepHeight || deltaZ < -(kMaxStepHeight * 2)) {
					traversable = false;
					break;
				}

				fromSubPt = toSubPt;
			}

			if (!traversable)
				continue;

			//  Get info about terrain at new point
			terrain = tileTerrain(_mapNum, centerTileCoords + *tDir, moveMask[1], testPt.z + 8,
								  testPt.z + height);

			//  Reject if terrain allows no entry
			if (terrain & (kTerrainImpassable | kTerrainRaised))
				continue;

#if VISUAL7
			TPLine(_centerPt, testPt);
#endif

			*cell |= cellVisited;

			//  If we're there, we're done
			if (testTileCoords == destTileCoords) {
				free(cellArray1);

				//  If the resulting height is significantly different
				//  from the _destination height, assume we're on a
				//  different level and return false.
				return ABS(testPt.z - destCoords.z) <= kMaxStepHeight;
			}

			//  Push the new point onto the queue->
			spush(TilePoint(qi.u + tDir->u, qi.v + tDir->v, testPt.z),
				  qi.cost + (deltaDistFromDest + kTileUVSize) / 4, dir);
		}
	}

	free(cellArray1);

	//  If we're here we've haven't found a path
	return false;
}

} // namespace Saga2
