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
#define VISUAL6 0
#define VISUAL7 0
extern WorldMapData *mapList;
PriorityQueue<QueueItem, 128> *squeue;

void spush(const TilePoint &tp, int cost, int direction) {
	QueueItem newItem;

	//  Don't search beyond map edges

	if (tp.u < 1 || tp.u >= searchDiameter - 1 || tp.v < 1 || tp.v >= searchDiameter - 1)
		return;

	newItem.u = tp.u; // coords of this point
	newItem.v = tp.v; //
	newItem.z = tp.z;
	newItem.cost = cost;
	newItem.direction = direction;
	newItem.platform = 0;

	squeue->insert(newItem);
}

/*  ordering of bits:

    u3v3 u3v2 u3v1 u3v0                 +U
    u2v3 u2v2 u2v1 u2v0    +V <---> -V   |
    u1v3 u1v2 u1v1 u1v0                  |
    u0v3 u0v2 u0v1 u0v0                 -U

     15      14      13      12      11      10      09      08
    ----    ----    ----    ----    ----    ----    ----    ----
    u3v3    u3v2    u3v1    u3v0    u2v3    u2v2    u2v1    u2v0

     07      06      05      04      03      02      01      00
    ----    ----    ----    ----    ----    ----    ----    ----
    u1v3    u1v2    u1v1    u1v0    u0v3    u0v2    u0v1    u0v0
*/

/*  0000 0110 0000 0000 <--transition masks
    0110 0110 0111 1110
    0110 0110 0111 1110
    0110 0000 0000 0000
     -U   +U   -V   +V

    0666 6660 0770 0ee0
*/

static const uint16 posUMask = 0x6660, negUMask = 0x0666, posVMask = 0x0770, negVMask = 0x0ee0;

uint16 sTerrainMasks[8] = {
    posUMask, negUMask, //  kDirUpLeft (U+)
    negVMask, posVMask, //  kDirDownLeft (V-)
    negUMask, posUMask, //  kDirDownRight (U-)
    posVMask, negVMask, //  kDirUpRight (V+)
};

void markOccupiedNearbyCells(ObjectID worldID, const TilePoint &startingCoords,
							 const TilePoint &_baseCoords, SimpleCellArray &cells) {
	//  Iterate through all actors in the region and mark areas
	//  as occupied.
	RegionalObjectIterator iter((GameWorld *)GameObject::objectAddress(worldID), _baseCoords,
								TilePoint(_baseCoords.u + (searchCenter << kTileUVShift) * 2,
										  _baseCoords.v + (searchCenter << kTileUVShift) * 2, 0));
	GameObject *obj = nullptr;

	for (iter.first(&obj); obj != nullptr; iter.next(&obj)) {
		TilePoint objLoc = obj->getLocation();
		ProtoObj *objProto = obj->proto();

		//  If the object is higher than the actor's head, or
		//  low enough to step over, then ignore it.
		if (objLoc.z >= startingCoords.z + 80 ||
			objLoc.z + objProto->height <= startingCoords.z + kMaxStepHeight / 2) {
			continue;
		}

		//  Calculate which tile actor is standing on.
		objLoc = (objLoc - _baseCoords) >> kTileUVShift;

		//  If that tile is in the search area, then mark it.
		if (objLoc.u >= 0 && objLoc.u < searchDiameter && objLoc.v >= 0 &&
			objLoc.v < searchDiameter) {
			cells[objLoc.u][objLoc.v] = cellOccupied;
		}
	}
}

static bool nearbySiteVisible(const TilePoint &_centerPt, bool offScreenOnly) {
	if (!offScreenOnly)
		return true;
	Point16 screenCoords; // screen coordinates

	//  Convert to XY coords.
	TileToScreenCoords(_centerPt, screenCoords);

	//  If the point is on-screen, then reject it.
	//  (We want the monsters to walk in from off-screen,
	//  not 'pop in').
	if (screenCoords.x >= -16 && screenCoords.x <= Native::displayLayout().mapWidth + 16 &&
		screenCoords.y >= -16 && screenCoords.y <= Native::displayLayout().mapHeight + 80) {
		return false;
	}

	return true;
}

static bool nearbyStepTraversable(TilePoint fromSubPt, int16 mapNum, int16 dir) {
	for (int16 i = 0; i < kTileSubSize; ++i) {
		TilePoint toSubPt = fromSubPt + tDirTable[dir];
		toSubPt.z = tileSlopeHeight(toSubPt, mapNum, 68);
		int16 deltaZ = toSubPt.z - fromSubPt.z;
		if (deltaZ > kMaxStepHeight || deltaZ < -(kMaxStepHeight * 2))
			return false;
		fromSubPt = toSubPt;
	}
	return true;
}

struct NearbyExpansion {
	int16 map;
	TilePoint tile, center;
	int32 distance;
};
static void expandNearbyCells(const QueueItem &qi, const NearbyExpansion &context,
							  SimpleCellArray &cells) {
	const auto &[_mapNum, centerTileCoords, _centerPt, distFromCenter] = context;
	SimpleCellArray *cellArray1 = &cells;
	StaticTilePoint *tDir;
	int16 dir;
	for (dir = kDirUpLeft; dir <= kDirUpRight; dir += 2) {
		uint32 terrain;
		uint8 *cell;
		TilePoint testPt;
		StandingTileInfo sti;

		uint16 *moveMask = &sTerrainMasks[dir - 1];

		tDir = &tDirTable2[dir];
		cell = &(*cellArray1)[qi.u + tDir->u][qi.v + tDir->v];

		//  Only visit each cell once. Do this before terrain
		//  is checked, to save time.
		if (*cell & cellVisited)
			continue;

		testPt = _centerPt + tDirTable3[dir];

		//  Get info about the terrain at that point
		terrain =
			tileTerrain(_mapNum, centerTileCoords, moveMask[0], _centerPt.z + 8, _centerPt.z + 68);

		//  Reject if we can't move
		if ((terrain & (kTerrainImpassable | kTerrainRaised)) && distFromCenter > 0)
			continue;

		//  Get the height of the terrain at the new point
		testPt.z = tileSlopeHeight(testPt, _mapNum, 68, &sti);

		//  If it's too high to step, then don't continue
		//			if (testPt.z - qi.z > kMaxStepHeight) continue;
		if (!nearbyStepTraversable(_centerPt, _mapNum, dir))
			continue;

		//  Get info about terrain at new point
		terrain = tileTerrain(_mapNum, centerTileCoords + *tDir, moveMask[1], testPt.z + 8,
							  testPt.z + 68);

		//  Reject if terrain allows no entry
		if (terrain & (kTerrainImpassable | kTerrainRaised))
			continue;

#if VISUAL6
		TPLine(_centerPt, testPt);
#endif

		*cell |= cellVisited;

		//  Push the new point onto the queue->
		//  (Cost is random so as to allow site selection to
		//  be somewhat non-deterministic).
		spush(TilePoint(qi.u + tDir->u, qi.v + tDir->v, testPt.z),
			  qi.cost + g_vm->_rnd->getRandomNumber(3), dir);
	}
}

TilePoint selectNearbySite(ObjectID worldID, const TilePoint &startingCoords, int32 minDist,
                           int32 maxDist,
                           bool offScreenOnly) { // true if we want it off-screen
	assert(isWorld(worldID));

	TilePoint _baseCoords, _baseTileCoords,
	    _centerPt, // The current center coordinates
	    _bestLoc;  // The best cell coordinates,
	// currently visited
	int16 _mapNum = GameWorld::IDtoMapNum(worldID);

	int32 bestRating = -100, bestPossible = (maxDist - minDist) / 2;

	QueueItem qi;

	//  Allocate the array of cells
	SimpleCellArray *cellArray1 = (SimpleCellArray *)malloc(sizeof *cellArray1);

	//  Nowhere indicates failure of the algorithm.
	_bestLoc = Nowhere;

	//  Calculate where search cells will be projected onto map
	_baseTileCoords.u = (startingCoords.u >> kTileUVShift) - searchCenter;
	_baseTileCoords.v = (startingCoords.v >> kTileUVShift) - searchCenter;
	_baseTileCoords.z = 0;

	_baseCoords.u = _baseTileCoords.u << kTileUVShift;
	_baseCoords.v = _baseTileCoords.v << kTileUVShift;
	_baseCoords.z = 0;

	//  Clear the search array and the queue
	memset(cellArray1, cellUnvisited, sizeof(*cellArray1));
	squeue->clear();

	markOccupiedNearbyCells(worldID, startingCoords, _baseCoords, *cellArray1);

	//  Push the starting location in the center of the array.

	spush(TilePoint(searchCenter, searchCenter, startingCoords.z),
	      1,  // initial cost is 1
	      0); // facing irrelevant

	while (squeue->remove(qi)) {
		TilePoint centerTileCoords, distVector;
		StaticTilePoint *tDir;
		int16 dir;
		int32 distFromCenter, rating;

		//  Calculate the distance between the current point and
		//  the center of the search
		distFromCenter = quickDistance(Point32(qi.u - searchCenter, qi.v - searchCenter));
		//				max( ABS( qi.u - searchCenter ), ABS( qi.v - searchCenter ) );

		//  Calculate the "goodness" of this cell -- is it in the
		//  middle of the band between min and max?
		rating = MIN(distFromCenter - minDist, maxDist - distFromCenter);

		//  Calculate the coordinates of the center in tiles
		centerTileCoords.u = qi.u + _baseTileCoords.u;
		centerTileCoords.v = qi.v + _baseTileCoords.v;
		centerTileCoords.z = 0;

		_centerPt.u = (centerTileCoords.u << kTileUVShift) + kTileUVSize / 2;
		_centerPt.v = (centerTileCoords.v << kTileUVShift) + kTileUVSize / 2;
		_centerPt.z = qi.z;

		//  If this is the best cell found so far, and it is not
		//  occupied, then mark it as the best cell.
		if (rating > bestRating && !((*cellArray1)[qi.u][qi.v] & cellOccupied) &&
			nearbySiteVisible(_centerPt, offScreenOnly)) {
			_bestLoc.u = qi.u;
			_bestLoc.v = qi.v;
			_bestLoc.z = qi.z;
			bestRating = rating;
			if (rating >= bestPossible)
				break;
		}

		if (distFromCenter >= maxDist)
			continue;

		expandNearbyCells(qi, {_mapNum, centerTileCoords, _centerPt, distFromCenter}, *cellArray1);
	}

	free(cellArray1);

	return _bestLoc != Nowhere
	           ? TilePoint(((_bestLoc.u + _baseTileCoords.u) << kTileUVShift) + kTileUVSize / 2,
	                       ((_bestLoc.v + _baseTileCoords.v) << kTileUVShift) + kTileUVSize / 2,
	                       _bestLoc.z)
	           : Nowhere;
}

} // namespace Saga2
