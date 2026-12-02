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

namespace Saga2 {
#define VISUAL5 0
extern WorldMapData *mapList;
void PathTileRegion::init(int16 map, const TilePoint &org, const TilePoint &a, PathTilePosInfo *arr,
                          uint8 *flagArray) {
	_mapNum = map;
	_origin = org;
	_area = a;
	_array = arr;
	_subMetaFlags = flagArray;

	_origin.z = _area.z = _subMetaArea.z = 0;
	_subMetaArea.u = (_area.u + (_origin.u & subMetaMask) + subMetaMask) >> subMetaShift;
	_subMetaArea.v = (_area.v + (_origin.v & subMetaMask) + subMetaMask) >> subMetaShift;

	//  clear all of the submetatile flags
	memset(_subMetaFlags, 0, (_subMetaArea.u * _subMetaArea.v + 7) >> 3);

	//  nullptr the tile pointers in the array
	int16 _arraySize = _area.u * _area.v;
	PathTilePosInfo *tiPtr = _array;
	for (; _arraySize > 0; _arraySize--, tiPtr++) {
		PathTilePosInfo &ptpi = *tiPtr;
		for (int i = 0; i < kMaxPlatforms; i++)
			ptpi[i].surfaceTile = nullptr;
	}
}

//  This function will load the submetatiles which overlay a specified
//  region into the array, if those submetatiles have not already been
//  loaded.
void PathTileRegion::fetchTileSection(const TilePoint &org, const TilePoint &a) {
	int16 flagIndex;
	int u, v;
	TilePoint secSubMetaOrigin, secSubMetaArea, relSubMeta;

#if VISUAL4
	TilePoint pt1, pt2;
	pt1 = pt2 = org << kTileUVShift;
	pt1.z = pt2.z = 0;
	pt2.u += (a.u << kTileUVShift);
	TPLine(pt1, pt2);
	pt1.u = pt2.u;
	pt1.v += (a.v << kTileUVShift);
	TPLine(pt1, pt2);
	pt2.v = pt1.v;
	pt2.u -= (a.u << kTileUVShift);
	TPLine(pt1, pt2);
	pt1.u = pt2.u;
	pt1.v -= (a.v << kTileUVShift);
	TPLine(pt1, pt2);
#endif

	//  Determine the origin and area of the specified tile section
	//  in submetatile coordinates
	secSubMetaOrigin.u = (org.u >> subMetaShift);
	secSubMetaOrigin.v = (org.v >> subMetaShift);
	secSubMetaArea.u = (a.u + (org.u & subMetaMask) + subMetaMask) >> subMetaShift;
	secSubMetaArea.v = (a.v + (org.v & subMetaMask) + subMetaMask) >> subMetaShift;

	for (u = 0; u < secSubMetaArea.u; u++) {
		relSubMeta.u = secSubMetaOrigin.u - (_origin.u >> subMetaShift) + u;
		relSubMeta.v = secSubMetaOrigin.v - (_origin.v >> subMetaShift);
		flagIndex = relSubMeta.u * _subMetaArea.v + relSubMeta.v;

		for (v = 0; v < secSubMetaArea.v; v++, flagIndex++) {
			//  Check the submetatile flag in the bit array
			if (!(_subMetaFlags[flagIndex >> 3] & (1 << (flagIndex & 7)))) {
				//  Load the submetatile and set its flag
				fetchSubMeta(TilePoint(secSubMetaOrigin.u + u, secSubMetaOrigin.v + v, 0));
				_subMetaFlags[flagIndex >> 3] |= 1 << (flagIndex & 7);
			}
		}
	}
}

//  This function will load a submeta tile in the array
void PathTileRegion::fetchActiveGroup(SubMetaPlatform &context, int u, int v, TileRef *tr) {
	WorldMapData *map = &mapList[_mapNum];
	const auto &tileReg = context.region;
	const auto &offset = context.offset;
	const auto &mCoords = context.meta;
	auto &tpFlags = context.flags;
	const int i = context.index;
	const int16 height = tr->tileHeight << 3;
	int16 flagIndex;
	ActiveItem *groupItem, *instanceItem;
	int16 state = 0;
	int16 tagU, tagV;
	int tempU, tempV;
	TilePoint absPos;
	TileRegion subMetaTag;
	TileRef *stateData;

	assert((uint16)tr->tile <= kActiveItemIndexNullID);
	groupItem = ActiveItem::activeItemAddress(ActiveItemID(_mapNum, tr->tile));

	tagU = u - ((tr->flags >> 1) & 0x07);
	tagV = v - ((tr->flags >> 4) & 0x07);

	subMetaTag.min.u = tagU;
	subMetaTag.max.u = tagU + groupItem->_data.group.uSize;
	subMetaTag.min.v = tagV;
	subMetaTag.max.v = tagV + groupItem->_data.group.vSize;

	if (subMetaTag.min.u < tileReg.min.u)
		subMetaTag.min.u = tileReg.min.u;
	if (subMetaTag.max.u > tileReg.max.u)
		subMetaTag.max.u = tileReg.max.u;
	if (subMetaTag.min.v < tileReg.min.v)
		subMetaTag.min.v = tileReg.min.v;
	if (subMetaTag.max.v > tileReg.max.v)
		subMetaTag.max.v = tileReg.max.v;

	//  Abspos is the absolute position of the
	//  group on the tile map.

	absPos.u = (mCoords.u << kPlatShift) | tagU;
	absPos.v = (mCoords.v << kPlatShift) | tagV;
	absPos.z = height;

	//  Look up the group instance in the hash.
	instanceItem = map->findHashedInstance(absPos, tr->tile);
	if (instanceItem)
		state = instanceItem->getInstanceState(_mapNum);

	stateData = &(map->activeItemData)[groupItem->_data.group.grDataOffset +
	                                   state * groupItem->_data.group.animArea];

	for (tempU = subMetaTag.min.u; tempU < subMetaTag.max.u; tempU++) {
		TileRef *rowData = &stateData[(tempU - tagU) * groupItem->_data.group.vSize];
		PathTilePosInfo *tempArrRow = &_array[(tempU + offset.u) * _area.v];

		for (tempV = subMetaTag.min.v; tempV < subMetaTag.max.v; tempV++) {
			flagIndex = ((tempU & subMetaMask) << subMetaShift) + (tempV & subMetaMask);

			tpFlags |= (1 << flagIndex);

			if (instanceItem)
				tr = &rowData[tempV - tagV];
#if DEBUG
			else {
				static TileRef dummyRef = {1, 0, 0};
				tr = &dummyRef;
			}
#endif
			tempArrRow[tempV + offset.v][i].surfaceTile = TileInfo::tileAddress(tr->tile);
			tempArrRow[tempV + offset.v][i].surfaceHeight = height + (tr->tileHeight << 3);
		}
	}
}

void PathTileRegion::fetchSubMeta(const TilePoint &subMeta) {
	WorldMapData *map = &mapList[_mapNum];

	TilePoint mCoords;
	MetaTile *mt;

	mCoords.u = subMeta.u >> 1;
	mCoords.v = subMeta.v >> 1;
	mCoords.z = 0;
	mt = map->lookupMeta(mCoords);

#if VISUAL5
	TilePoint pt1, pt2;
	pt1 = pt2 = subMeta << (subMetaShift + kTileUVShift);
	pt1.z = pt2.z = 0;
	pt2.u += (subMetaSize << kTileUVShift);
	TPLine(pt1, pt2);
	pt1.u = pt2.u;
	pt1.v += (subMetaSize << kTileUVShift);
	TPLine(pt1, pt2);
	pt2.v = pt1.v;
	pt2.u -= (subMetaSize << kTileUVShift);
	TPLine(pt1, pt2);
	pt1.u = pt2.u;
	pt1.v -= (subMetaSize << kTileUVShift);
	TPLine(pt1, pt2);
#endif

	if (mt) {
		TileRegion tileReg;
		TilePoint offset;

		tileReg.min.u = (subMeta.u << subMetaShift) - _origin.u;
		offset.u = tileReg.min.u + subMetaSize < _area.u ? subMetaSize : _area.u - tileReg.min.u;
		tileReg.min.v = (subMeta.v << subMetaShift) - _origin.v;
		offset.v = tileReg.min.v + subMetaSize < _area.v ? subMetaSize : _area.v - tileReg.min.v;

		if (tileReg.min.u < 0) {
			offset.u += tileReg.min.u;
			tileReg.min.u = 0;
		}
		if (tileReg.min.v < 0) {
			offset.v += tileReg.min.v;
			tileReg.min.v = 0;
		}

		//  Compute tile region relative to metatile
		tileReg.min.u = (tileReg.min.u + _origin.u) & kPlatMask;
		tileReg.max.u = tileReg.min.u + offset.u;
		tileReg.min.v = (tileReg.min.v + _origin.v) & kPlatMask;
		tileReg.max.v = tileReg.min.v + offset.v;

		assert(tileReg.max.u <= kPlatformWidth);
		assert(tileReg.max.v <= kPlatformWidth);

		//  Compute the offset of base tile in metatile to origin
		offset.u = ((subMeta.u >> 1) << kPlatShift) - _origin.u;
		offset.v = ((subMeta.v >> 1) << kPlatShift) - _origin.v;

		for (int i = 0; i < kMaxPlatforms; i++) {
			SubMetaPlatform context{tileReg, offset, mCoords, i};
			auto &tpFlags = context.flags;
			Platform *p;
			int u, v;
			TileRef *tr;
			int16 height;

			if ((p = mt->fetchPlatform(_mapNum, i)) == nullptr)
				continue;

			if (!(p->flags & kPlVisible))
				continue;

			for (u = tileReg.min.u; u < tileReg.max.u; u++) {
				PathTilePosInfo *arrRow = &_array[(u + offset.u) * _area.v];

				assert(u >= 0);
				assert(u < kPlatformWidth);

				for (v = tileReg.min.v; v < tileReg.max.v; v++) {
					int16 flagIndex = ((u & subMetaMask) << subMetaShift) | (v & subMetaMask);

					assert(v >= 0);
					assert(v < kPlatformWidth);

					if (!(tpFlags & (1 << flagIndex))) {
						tpFlags |= (1 << flagIndex);

						tr = &p->tiles[u][v];
						height = tr->tileHeight << 3;

						if (tr->flags & kTrTileTAG) {
							fetchActiveGroup(context, u, v, tr);
						} else {
							arrRow[v + offset.v][i].surfaceTile = TileInfo::tileAddress(tr->tile);
							arrRow[v + offset.v][i].surfaceHeight = height;
						}
					}
				}
			}
		}
	}
}

inline uint32 makeMask16(int minBit, int maxBit) { return (1 << maxBit) - (1 << minBit); }

static void computePointMask(PointMask *ptMask, const TileRegion &baseMaskArea, int dir,
							 int ptNum) {
	int u, v;
	TileRegion ptMaskArea;
	uint16 tempMask[16];

	//  Compute the point mask area
	ptMaskArea.min = baseMaskArea.min + tDirTable2[dir] * (ptNum + 1);
	ptMaskArea.max = baseMaskArea.max + tDirTable2[dir] * (ptNum + 1);

	ptMask->offset.u = ptMaskArea.min.u >> kTileSubShift;
	ptMask->offset.v = ptMaskArea.min.v >> kTileSubShift;

	ptMaskArea.max.u -= ptMaskArea.min.u & ~kSubTileMask;
	ptMaskArea.min.u &= kSubTileMask;
	ptMaskArea.max.v -= ptMaskArea.min.v & ~kSubTileMask;
	ptMaskArea.min.v &= kSubTileMask;

	ptMask->size.u = (ptMaskArea.max.u + kTileSubMask) >> kTileSubShift;
	ptMask->size.v = (ptMaskArea.max.v + kTileSubMask) >> kTileSubShift;

	memset(tempMask, 0, sizeof(tempMask));

	uint16 vMask = makeMask16(ptMaskArea.min.v, ptMaskArea.max.v);
	for (u = ptMaskArea.min.u; u < ptMaskArea.max.u; u++)
		tempMask[u] = vMask;

	for (u = 0; u < ptMask->size.u; u++) {
		uint16 *srcMask = &tempMask[u << 2];
		uint16 *destMask = &ptMask->mask[u << 2];

		for (v = 0; v < ptMask->size.v; v++) {
			switch (v) {
			case 0:
				destMask[0] = (srcMask[0] & 0x000f) | (srcMask[1] & 0x000f) << 4 |
							  (srcMask[2] & 0x000f) << 8 | (srcMask[3] & 0x000f) << 12;
				break;

			case 1:
				destMask[1] = (srcMask[0] & 0x00f0) >> 4 | (srcMask[1] & 0x00f0) |
							  (srcMask[2] & 0x00f0) << 4 | (srcMask[3] & 0x00f0) << 8;
				break;

			case 2:

				destMask[2] = (srcMask[0] & 0x0f00) >> 8 | (srcMask[1] & 0x0f00) >> 4 |
							  (srcMask[2] & 0x0f00) | (srcMask[3] & 0x0f00) << 4;
				break;

			case 3:
				destMask[3] = (srcMask[0] & 0xf000) >> 12 | (srcMask[1] & 0xf000) >> 8 |
							  (srcMask[2] & 0xf000) >> 4 | (srcMask[3] & 0xf000);
			}
		}
	}
}

void DirMaskGroup::computeMask(uint8 objSection) {
	bool diagExpand;
	int dir;
	struct {
		int16 min;
		int16 max;
	} area;

	_crossSection = objSection;

	//  Calculate the area in subtiles the object occupies.  Since U and
	//  V coordinates will alway equal each other, there is no need to
	//  calculate both.
	area.min = ((kTileUVSize / 2) - objSection) >> kSubTileShift;
	area.max = ((kTileUVSize / 2) + objSection + kSubTileMask) >> kSubTileShift;

	//  Determine if the cross section is wide enough that the diaginal
	//  masks need to be expanded outward one subtile
	diagExpand = (objSection - 1) & 0x2;

	for (dir = 0; dir < 8; dir++) {
		int ptNum;
		TileRegion baseMaskArea;

		//  Calculate the base mask from which all of the point masks
		//  will be derived
		baseMaskArea.min.u = baseMaskArea.min.v = area.min;
		baseMaskArea.max.u = baseMaskArea.max.v = area.max;

		if (!(dir & 0x1) && diagExpand) {
			switch (dir >> 1) {
			case 0:
				baseMaskArea.min.u--;
				baseMaskArea.max.v--;
				break;
			case 1:
				baseMaskArea.max.u++;
				baseMaskArea.min.v--;
				break;
			case 2:
				baseMaskArea.max.u++;
				baseMaskArea.max.v++;
				break;
			case 3:
				baseMaskArea.min.u--;
				baseMaskArea.max.v++;
			}
		}

		for (ptNum = 0; ptNum < 4; ptNum++) {
			computePointMask(&_dMask[dir]._pathPt[ptNum], baseMaskArea, dir, ptNum);
		}
	}
}

DirMaskGroup *MaskComputer::computeMask(uint8 _crossSection) {
	DirMaskGroup *maskGroup;
	int i;

	//  Check if this mask group has already been computed
	for (i = 0; i < _arraySize; i++) {
		maskGroup = _ptrArray[i];

		if (maskGroup->_crossSection == _crossSection) {
			//  This mask group has already been computed
			if (i > 0) {
				//  Move the reference to this mask group up one position
				_ptrArray[i] = _ptrArray[i - 1];
				_ptrArray[i - 1] = maskGroup;
			}

			return maskGroup;
		}
	}

	if (_arraySize < ARRAYSIZE(_array)) {
		//  Allocate a new place for this mask group
		maskGroup = _ptrArray[_arraySize] = &_array[_arraySize];
		_arraySize++;
	} else
		//  Discard last referenced mask group in array
		maskGroup = _ptrArray[ARRAYSIZE(_array) - 1];

	//  Compute the new group of masks
	maskGroup->computeMask(_crossSection);

	return maskGroup;
}

uint32 tileTerrain(PathTilePosInfo *tilePos, int16 mask, int16 minZ, int16 maxZ) {
	uint32 terrain = 0;

	for (int i = 0; i < kMaxPlatforms; i++) {
		int32 height, tileMinZ, tileMaxZ;
		TileInfo *ti;

		ti = (*tilePos)[i].surfaceTile;

		if (ti) {
			height = (*tilePos)[i].surfaceHeight;
			TileAttrs &attrs = ti->attrs;
			tileMinZ = tileMaxZ = height;
			int32 combinedMask = ti->combinedTerrainMask();

			if (combinedMask & kTerrainRaised)
				tileMaxZ += attrs.terrainHeight;
			if (combinedMask & kTerrainWater)
				tileMinZ -= attrs.terrainHeight;

			if (tileMinZ < maxZ && tileMaxZ >= minZ) {
				uint32 terrainResult = 0, tileFgdTerrain = (1 << attrs.fgdTerrain),
				       tileBgdTerrain = (1 << attrs.bgdTerrain);

				//  If only checking the top of raised terrain treat it
				//  as if it were normal terrain.
				if (minZ + kMaxStepHeight >= tileMaxZ) {
					if (tileFgdTerrain & kTerrainSupportingRaised)
						tileFgdTerrain = kTerrainNormal;
					if (tileBgdTerrain & kTerrainSupportingRaised)
						tileBgdTerrain = kTerrainNormal;
				}

				if (mask & attrs.terrainMask)
					terrainResult |= tileFgdTerrain;

				if (mask & ~attrs.terrainMask)
					terrainResult |= tileBgdTerrain;

				//  This prevents actors from walking through
				//  catwalks and other surfaces which have no bottom.

				if ((terrainResult & kTerrainSolidSurface) && height > minZ + kMaxStepHeight) {
					terrainResult |= kTerrainStone;
				}

				terrain |= terrainResult;
			}
		}
	}
	return terrain;
}

const uint32 terrainSink = kTerrainInsubstantial | kTerrainSupportingRaised | kTerrainWater;

static bool pathSupportHeight(PathTileInfo *pti, const TilePoint &pt, const TilePoint &subTile,
							  int &supportHeight, int16 &tileBase) {
	TileInfo *ti = pti->surfaceTile;
	int height = pti->surfaceHeight;
	TileAttrs &attrs = ti->attrs;
	tileBase = height;
	int32 subTileTerrain = attrs.testTerrain(calcSubTileMask(subTile.u, subTile.v));
	if (subTileTerrain & terrainSink) {
		if (subTileTerrain & kTerrainInsubstantial)
			return false;
		else if (subTileTerrain & kTerrainSupportingRaised)
			// calculate height of raised surface
			supportHeight = height + attrs.terrainHeight;
		else {
			// calculate depth of water
			supportHeight = height - attrs.terrainHeight;
			tileBase = supportHeight;
		}
	} else
		// calculate height of unraised surface
		supportHeight = height + ptHeight(TilePoint(pt.u & kTileUVMask, pt.v & kTileUVMask, 0),
										  attrs.cornerHeight);

	return true;
}

int16 tileSlopeHeight(PathTileRegion &tileArr, const TilePoint &pt, GameObject *obj,
                      PathTileInfo *ptiResult, uint8 *platformResult) {
	//  Calculate coordinates of tile and subtile
	TilePoint tileCoords = pt >> kTileUVShift, subTile((pt.u >> kSubTileShift) & kSubTileMask,
	                                                   (pt.v >> kSubTileShift) & kSubTileMask, 0);

	PathTileInfo highestTile, lowestTile;
	int supportHeight, highestSupportHeight, lowestSupportHeight;
	uint32 highestSupportPlatform = 0, lowestSupportPlatform = 0;
	bool highestTileFlag, lowestTileFlag;
	PathTilePosInfo &tilePosInfo = *tileArr.tilePos(tileCoords);

	highestSupportHeight = -100;
	lowestSupportHeight = 0x7FFF;
	highestTileFlag = false;
	lowestTileFlag = false;
	int objProtHt = obj->proto()->height;

	//  Search each platform until we find a tile which is under
	//  the character.

	for (int i = 0; i < kMaxPlatforms; i++) {
		PathTileInfo *pti = ((PathTileInfo *)(&tilePosInfo)) + i; // &tilePosInfo[i];
		TileInfo *ti = pti->surfaceTile;

		if (!ti)
			continue;
		int16 tileBase;
		if (!pathSupportHeight(pti, pt, subTile, supportHeight, tileBase))
			continue;

		//  See if the tile is a potential supporting surface
		if (tileBase < pt.z + objProtHt && supportHeight >= highestSupportHeight &&
			(ti->combinedTerrainMask() & (kTerrainSurface | kTerrainRaised))) {
			highestTileFlag = true;
			highestTile = *pti;
			highestSupportHeight = supportHeight;
			highestSupportPlatform = i;
		} else if (!highestTileFlag && supportHeight <= lowestSupportHeight &&
				   (ti->combinedTerrainMask() & (kTerrainSurface | kTerrainRaised))) {
			lowestTileFlag = true;
			lowestTile = *pti;
			lowestSupportHeight = supportHeight;
			lowestSupportPlatform = i;
		}
	}

	if (highestTileFlag) {
		if (ptiResult)
			*ptiResult = highestTile;
		if (platformResult)
			*platformResult = highestSupportPlatform;
		return highestSupportHeight;
	}
	if (lowestTileFlag) {
		if (ptiResult)
			*ptiResult = lowestTile;
		if (platformResult)
			*platformResult = lowestSupportPlatform;
		return lowestSupportHeight;
	}

	if (ptiResult) {
		ptiResult->surfaceTile = nullptr;
		ptiResult->surfaceHeight = 0;
	}
	if (platformResult)
		*platformResult = 0;

	return 0;
}

} // namespace Saga2
