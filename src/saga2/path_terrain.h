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

#ifndef SAGA2_PATH_TERRAIN_H
#define SAGA2_PATH_TERRAIN_H
#include "saga2/priqueue.h"
#include "saga2/saga2.h"
#include "saga2/tile.h"
namespace Saga2 {
struct QueueItem {
	int16 z;             // height over terrain
	uint8 u, v;          // relative coords of cell
	uint8 platform;      // platform number of cell
	Direction direction; // direction out of cell
	uint8 pad;
	int16 cost; // Cost to get to this cell

	QueueItem() {
		z = 0;
		u = v = 0;
		platform = 0;
		pad = 0;
		cost = 0;
		direction = 0;
	}

	operator int() { return cost; }
};
extern PriorityQueue<QueueItem, 128> *squeue;
extern StaticTilePoint tDirTable2[8], tDirTable3[8];
// Internal terrain cache and masks shared by the path-search implementation.
inline constexpr int searchCenter = 13, searchDiameter = searchCenter * 2;
inline constexpr int subMetaSize = 4, subMetaShift = 2, subMetaMask = subMetaSize - 1;
extern StaticTilePoint tDirTable[8];
struct PathTileInfo {
	TileInfo *surfaceTile;
	int16 surfaceHeight;

	PathTileInfo() : surfaceTile(nullptr), surfaceHeight(0) {}
};

typedef PathTileInfo PathTilePosInfo[kMaxPlatforms];

typedef PathTilePosInfo PathTilePosArray[searchDiameter + 4][searchDiameter + 4];

typedef uint8
    PathSubMetaFlags[((((searchDiameter + subMetaMask + 4) * (searchDiameter + subMetaMask + 4)) >>
                       subMetaShift) +
                      7) >>
                     3];

//  This class manages an array containing terrain information, which
//  will be loaded on the fly as the path finder needs it.
class PathTileRegion {

	friend class PathRequest;

	int16 _mapNum; //  The map number of the terrain data

	TilePoint _origin, //  The base tile coords of the array
	    _area,         //  The size of the array in tiles
	    _subMetaArea;  //  The number of submetatiles overlaying
	//  the array area
	PathTilePosInfo *_array; //  The pointer to the array
	uint8 *_subMetaFlags;    //  A bit array indicating which
	//  submetatiles have been loaded

	struct SubMetaPlatform {
		const TileRegion &region;
		const TilePoint &offset, &meta;
		int index;
		uint16 flags = 0;
	};
	void fetchActiveGroup(SubMetaPlatform &context, int u, int v, TileRef *tr);
	void fetchPlatformCells(SubMetaPlatform &context, Platform *platform);
	void fetchSubMeta(const TilePoint &subMeta);

  public:
	PathTileRegion() {
		_mapNum = 0;
		_array = nullptr;
		_subMetaFlags = nullptr;
	}

	void init(int16 map, const TilePoint &org, const TilePoint &a, PathTilePosInfo *arr,
	          uint8 *flagArray);

	void fetchTileSection(const TilePoint &org, const TilePoint &a);
	PathTilePosInfo *tilePos(const TilePoint &pos) {
		assert(pos.u >= _origin.u && (pos.u - _origin.u) < _area.u);
		assert(pos.v >= _origin.v && (pos.v - _origin.v) < _area.v);
		return &_array[(pos.u - _origin.u) * _area.v + pos.v - _origin.v];
	}
};

//  Initialize the path tile region
struct PointMask {
	TilePoint size;
	TilePoint offset;
	uint16 mask[16];
};

//  Represents the subtile masks of each point on a path in a single
//  direction
class DirMask {
	friend class DirMaskGroup;

	PointMask _pathPt[4];

  public:
	PointMask &operator[](int16 index) { return _pathPt[index]; }
};

//  Represents the subtile masks of each path in all eight direction
class DirMaskGroup {
	friend class MaskComputer;

	uint8 _crossSection;
	DirMask _dMask[8];

	void computeMask(uint8 objSection);

  public:
	DirMaskGroup() : _crossSection(0) {}
	DirMask &operator[](int16 index) { return _dMask[index]; }
};

//  The class which will compute all of the subtile masks for an object
class MaskComputer {

  private:
	DirMaskGroup _array[8], *_ptrArray[8];
	int16 _arraySize;

  public:
	MaskComputer() : _arraySize(0) {
		for (int i = 0; i < 8; i++)
			_ptrArray[i] = nullptr;
	}

	DirMaskGroup *computeMask(uint8 objSection);
};

//  return a word with the bit (minBit) to bit (maxBit-1) all set,
//  and all other bits reset.

uint32 tileTerrain(PathTilePosInfo *tilePos, int16 mask, int16 minZ, int16 maxZ);
int16 tileSlopeHeight(PathTileRegion &tileArray, const TilePoint &pt, GameObject *obj,
                      PathTileInfo *ptiResult, uint8 *platformResult);
} // namespace Saga2
#endif
