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

#ifndef SAGA2_TILE_INTERNAL_H
#define SAGA2_TILE_INTERNAL_H
#include "saga2/hresmgr.h"
#include "saga2/tile.h"
namespace Saga2 {
// Shared implementation state for tile resources, picking and rendering.
inline constexpr uint32 tileTerrainID = MKTAG('T', 'E', 'R', 0),
                        platformID = MKTAG('P', 'L', 'T', 0), metaID = MKTAG('M', 'E', 'T', 0),
                        mapID = MKTAG('M', 'A', 'P', 0), tagID = MKTAG('T', 'A', 'G', 0),
                        tagDataID = MKTAG('T', 'G', 'D', 0), tagStateID = MKTAG('T', 'S', 'T', 0),
                        assocID = MKTAG('A', 'S', 'C', 0), cycleID = MKTAG('C', 'Y', 'C', 'L');

enum SurfaceType {
	surfaceHoriz, //  Level surface
	surfaceVertV, //  Vertical surface, parallel to V axis
	surfaceVertU  //  Vertical surface, parallel to U axis
};
void updateSpeech();
void setAreaSound(const TilePoint &baseCoords);

/* ===================================================================== *
   Bank switching interface
 * ===================================================================== */

extern TileBankPtr tileBanks[kMaxBanks];

void updateHandleRefs(const TilePoint &pt); //, StandingTileInfo *stiResult )
void updateFrameCount();

/* ===================================================================== *
   Prototypes
 * ===================================================================== */

extern hResContext *tileRes; // tile resource handle

void drawPlatform(gPixelMap &drawMap,
                  Platform **pList,  // platforms to draw
                  Point16 screenPos, // screen position
                  int16 uOrg,        // for TAG search
                  int16 vOrg);       // for TAG search

bool isTilePixelOpaque(int16 baseX,     // X coordinate relative to base
                       int16 baseY,     // Y coordinate relative to base
                       int16 mapHeight, // pixel height of tile's bitmap
                       uint8 *td);      // packed tile bitmap

SurfaceType pointOnTile(TileInfo *ti, const Point32 &tileRel, int16 h, const TilePoint &tCoords,
                        TilePoint &pickCoords, TilePoint &floorCoords);

bool validSurface(const TilePoint &tileCoords, const TilePoint &pickCoords);

void markMetaAsVisited(const TilePoint &pt);

/* ===================================================================== *
   Prototypes
 * ===================================================================== */

extern void buildDisplayList();
extern void drawDisplayList();
// extern void evaluateActorNeeds( int32 );
extern void updateActorTasks();
extern void updateObjectAppearances(int32 deltaTime);
extern void getViewTrackPos(TilePoint &tp);
extern GameObject *getViewCenterObject();
void freeAllTileBanks();

void cycleTiles(uint32 elapsed);

#if DEBUG
void TPLine(const TilePoint &start, const TilePoint &stop);
#endif

void drawFloatingWindows(gPort &, const Point16 &, const Rect16 &clip);
void drawGameTime(gPort &, const Point16 &, const Rect16 &clip, bool captureBackground);

extern int16 worldCount, lastMapNum;
extern ObjectID viewCenterObject;
extern int32 lastUpdateTime;
extern StaticPoint32 tileScroll, targetScroll;
extern StaticPoint16 fineScroll;
extern StaticTilePoint ripTableCoords;
extern RipTable *ripTableList;
extern WorldMapData *mapList;
extern PlatformCacheEntry *platformCache;
extern int16 _cycleCount;
extern CyclePtr _cycleList;
int16 ptHeight(const TilePoint &tp, uint8 *cornerHeight);
void buildRipTables();
void buildRoofTable();
#if DEBUG
void TPLine(const TilePoint &start, const TilePoint &stop);
#endif
void drawMetaTiles(gPixelMap &drawMap);
} // namespace Saga2
#endif
