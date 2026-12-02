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

//  Defines to turn on visual debugging aids for path finder.
#define VISUAL1     0
//1 for paths considered
#define VISUAL2     0
//2 unused
#define VISUAL3     0
//3 unused
#define VISUAL4     0
//4 for fetchTileSection
#define VISUAL5     0
//5 for fetchSubMeta
#define VISUAL6     0
//6 for selectNearbySite
#define VISUAL7     0
//7 for checkPath

#if VISUAL1 || VISUAL2 || VISUAL4 || VISUAL5 || VISUAL6 || VISUAL7
void TPLine(const TilePoint &start, const TilePoint &stop);
#endif

/* ===================================================================== *
   Imports
 * ===================================================================== */

extern WorldMapData         *mapList;

/* ===================================================================== *
   Types
 * ===================================================================== */

const int           straightBaseCost    = 4,
                    diagBaseCost        = 6,
                    straightEasyCost    = straightBaseCost + 2,
                    straightNormalCost  = straightBaseCost + 4,
                    straightHardCost    = straightBaseCost + 8,
                    diagEasyCost        = diagBaseCost + 3,
                    diagNormalCost      = diagBaseCost + 6,
                    diagHardCost        = diagBaseCost + 12;

StaticTilePoint tDirTable[8] = {{4, 4, 0},   {0, 4, 0},  {-4, 4, 0}, {-4, 0, 0},
                                {-4, -4, 0}, {0, -4, 0}, {4, -4, 0}, {4, 0, 0}};

StaticTilePoint tDirTable2[8] = {{1, 1, 0},   {0, 1, 0},  {-1, 1, 0}, {-1, 0, 0},
                                 {-1, -1, 0}, {0, -1, 0}, {1, -1, 0}, {1, 0, 0}};

StaticTilePoint tDirTable3[8] = {{16, 16, 0},   {0, 16, 0},  {-16, 16, 0}, {-16, 0, 0},
                                 {-16, -16, 0}, {0, -16, 0}, {16, -16, 0}, {16, 0, 0}};

/* ===================================================================== *
   The PathTileRegion class
 * ===================================================================== */

/* ===================================================================== *
   The PathArray and QueueItem types
 * ===================================================================== */

//  Represents a single cell on the path array

struct PathCell {
	uint8           direction;              // direction into cell
	int8            platformDelta;          // platform difference of cell
	int16           height;                 // height above floor
	int16           cost;                   // cost to get there
};

//  Virtual array of cells representing the path region we will search.
class PathArray {
public:

	enum {
		chunkTileDiameter = 4,
		regionChunkDiameter = (searchDiameter + chunkTileDiameter - 1) / chunkTileDiameter
	};

private:
	//  Search sub-region class.
	struct PathArrayChunk {
		uint16      mask;       //  Mask indicating which cells in chunk are
		//  allocated
		//  The cell array
		PathCell    array[chunkTileDiameter][chunkTileDiameter];

		PathArrayChunk() : mask(0) {}
	};

	//  Master array of chunk pointers
	PathArrayChunk  *_array[kMaxPlatforms][regionChunkDiameter][regionChunkDiameter];
public:

	//  Exception class
	class CellAllocationFailure {};

	//  Constructor
	PathArray();

	//  Destructor
	~PathArray();

	//  Make a new cell or access an existing cell.  If the specified
	//  cell already exists *newCell will be set to false, else it will
	//  be true.  If it fails to allocate a new cell it will throw
	//  a CellAllocationFailure.
	PathCell *makeCell(int plat, int uCoord, int vCoord, bool *newCell);

	//  Get a pointer to an existing cell.  If the specified cell has
	//  not been created, it will return nullptr.
	PathCell *getCell(int plat, int uCoord, int vCoord);

	//  Delete an existing cell
	void deleteCell(int plat, int uCoord, int vCoord);

	//  Delete all existing cells
	void reset();
};

//  Constructor
PathArray::PathArray() {
	int     plat, chunkU, chunkV;

	for (plat = 0; plat < kMaxPlatforms; plat++) {
		for (chunkU = 0; chunkU < regionChunkDiameter; chunkU++) {
			for (chunkV = 0; chunkV < regionChunkDiameter; chunkV++)
				_array[plat][chunkU][chunkV] = nullptr;
		}
	}
}

//  Destructor
PathArray::~PathArray() {
	reset();
}


//  Make a new cell or access an existing cell.  If the specified
//  cell already exists *newCell will be set to false, else it will
//  be true.  If it fails to allocate a new cell it will throw
//  a CellAllocationFailure.
PathCell *PathArray::makeCell(int plat, int uCoord, int vCoord, bool *newCell) {
	assert(plat >= 0 && plat < kMaxPlatforms);
	assert(uCoord >= 0 && uCoord < searchDiameter);
	assert(vCoord >= 0 && vCoord < searchDiameter);
	assert(newCell != nullptr);

	//  Compute the chunk coords
	int             chunkUCoord = uCoord >> 2,
	                chunkVCoord = vCoord >> 2;

	//  Get a pointer to the chunk pointer in the array
	PathArrayChunk  **chunkPtrPtr = &_array[plat][chunkUCoord][chunkVCoord];

	//  Get existing chunk or allocate a new one
	if (*chunkPtrPtr != nullptr || (*chunkPtrPtr = new PathArrayChunk) !=  nullptr) {
		PathArrayChunk  *chunkPtr = *chunkPtrPtr;
		uint16          chunkCellMask;

		//  Compute the coordinates of the cell relative to the chunk
		uCoord &= chunkTileDiameter - 1;
		vCoord &= chunkTileDiameter - 1;

		//  Compute the bit mask of the cell within the chunk
		chunkCellMask = 1 << ((uCoord << 2) | vCoord);

		//  Determine if this is a new cell
		*newCell = (chunkPtr->mask & chunkCellMask) == 0;

		//  Mark the cell as allocated
		chunkPtr->mask |= chunkCellMask;

		return &chunkPtr->array[uCoord][vCoord];
	} else {
		//  Failed to allocate cell so throw exception
		error("Cell Allocation failure");
	}
}

//  Get a pointer to an existing cell.  If the specified cell has
//  not been created, it will return nullptr.
PathCell *PathArray::getCell(int plat, int uCoord, int vCoord) {
	assert(plat >= 0 && plat < kMaxPlatforms);
	assert(uCoord >= 0 && uCoord < searchDiameter);
	assert(vCoord >= 0 && vCoord < searchDiameter);

	//  Compute the chunk coords
	int             chunkUCoord = uCoord >> 2,
	                chunkVCoord = vCoord >> 2;
	uint16          chunkCellMask;

	PathArrayChunk  *chunkPtr = _array[plat][chunkUCoord][chunkVCoord];

	if (chunkPtr == nullptr) return nullptr;

	//  Compute the coordinates of the cell relative to the chunk
	uCoord &= chunkTileDiameter - 1;
	vCoord &= chunkTileDiameter - 1;

	//  Compute the bit mask of the cell within the chunk
	chunkCellMask = 1 << ((uCoord << 2) | vCoord);

	//  Determine if cell has been allocated
	if ((chunkPtr->mask & chunkCellMask) == 0)
		return nullptr;

	return &chunkPtr->array[uCoord][vCoord];
}

void PathArray::deleteCell(int plat, int uCoord, int vCoord) {
	assert(plat >= 0 && plat < kMaxPlatforms);
	assert(uCoord >= 0 && uCoord < searchDiameter);
	assert(vCoord >= 0 && vCoord < searchDiameter);

	//  Compute the chunk coords
	int             chunkUCoord = uCoord >> 2,
	                chunkVCoord = vCoord >> 2;
	uint16          chunkCellMask;

	PathArrayChunk  *chunkPtr = _array[plat][chunkUCoord][chunkVCoord];

	if (chunkPtr == nullptr)
		return;

	//  Compute the coordinates of the cell relative to the chunk
	uCoord &= chunkTileDiameter - 1;
	vCoord &= chunkTileDiameter - 1;

	//  Compute the bit mask of the cell within the chunk
	chunkCellMask = 1 << ((uCoord << 2) | vCoord);

	//  Clear the bit
	chunkPtr->mask &= ~chunkCellMask;
}

//  Delete all existing cells
void PathArray::reset() {
	int     plat, chunkU, chunkV;

	for (plat = 0; plat < kMaxPlatforms; plat++) {
		for (chunkU = 0; chunkU < regionChunkDiameter; chunkU++) {
			for (chunkV = 0; chunkV < regionChunkDiameter; chunkV++) {
				PathArrayChunk      **chunkPtrPtr;

				chunkPtrPtr = &_array[plat][chunkU][chunkV];

				delete *chunkPtrPtr;
				*chunkPtrPtr = nullptr;
			}
		}
	}
}

//  Represents an entry in the queue




/* ===================================================================== *
   The MaskComputer class
 * ===================================================================== */

//  Represents the subtile mask of an object at a single point
/* ===================================================================== *
   PathRequest Class
 * ===================================================================== */

enum PathResult {
	pathNotDone,
	pathDone,
	pathAborted
};

//  This if the base class for all PathRequests
class PathRequest {
	friend void addPathRequestToQueue(PathRequest *pr);

protected:
	Actor           *_actor;                 // actor path applies to.
	int16           _smartness;              // how intelligent?
	MotionTask      *_mTask;                 // which motion task started this
	uint8           _flags;

	enum pathFlags {
		aborted     = (1 << 0),             // path request has been aborted

		completed   = (1 << 1),             // pathfinder has found best path
		run         = (1 << 2)
	};

	enum {
		kPathSize = 16
	};

	//  These static members are initialized when the path request
	//  becomes the current active request being serviced.
	static TilePoint *_path;
	static int16      _pathLength;

	static StaticTilePoint  _baseCoords,
	       _baseTileCoords,
	       _centerPt,       // The current center coordinates
	       _bestLoc;        // The best cell coordinates,
	// currently visited

	static uint8            _centerPlatform,
	       _bestPlatform;

	static int16            _fetchRadius;

	static int32            _firstTick,
	       _lastTick,
	       _timeLimit;

	static DirMaskGroup     *_dirMasks;

	//  Calculates the center point given the base coordinate of the
	//  cell array and a queue item which contains cell coordinates.
	static void calcCenterPt(const TilePoint &baseTileCoords_, const QueueItem &qi) {
		_centerPt.u = ((baseTileCoords_.u + qi.u) << kTileUVShift)
		             +   kTileUVSize / 2;
		_centerPt.v = ((baseTileCoords_.v + qi.v) << kTileUVShift)
		             +   kTileUVSize / 2;
		_centerPt.z = qi.z;

		_centerPlatform = qi.platform;
	}

	//  Constructor
	PathRequest(Actor *a, int16 howSmart);

public:
	static PathTileRegion   *_tileArray;

	virtual ~PathRequest() {
		if (_path)
			delete[] _path;

		_path = nullptr;
	}

	void requestAbort() {
		_flags |= aborted;
  _mTask=nullptr;_actor=nullptr;
	}

	void collectObstacleVolumes();
	void seedStartingCells(const TilePoint &startingCoords, uint8 pCross);
	virtual void initialize();
	TilePoint *collectResultVertices(TilePoint *begin, TilePoint *res);
	int16 buildResultPath();
	virtual void finish();           // completion method
	virtual void abortReq();                // abnormal termination method

	void fetchForwardTiles(const QueueItem &qi);
	struct NeighborScan {
		TilePoint point;
		PathTileInfo tile;
		uint8 platform;
		uint32 terrain = 0;
	};
	bool sweepMaskCells(const PointMask &mask, const TileRegion &region, const TileRegion &volume,
						NeighborScan &scan);
	bool sweepNeighbor(int32 dir, const TilePoint &centerTileCoords, NeighborScan &scan);
	void visitNeighbor(const QueueItem &qi, int32 dir, const TilePoint &centerTileCoords);
	bool blockedByObject(const TileRegion &actorVolume, int u, int v);
	PathResult findPath();

	//  Set and evaluate a new center location.
	virtual bool setCenter(
	    const TilePoint &_baseTileCoords,
	    const QueueItem &qi) = 0;

	//  Determine if path request will allow a move to the specified
	//  location
	virtual bool validMove(const TilePoint &testPt) = 0;

	//  Virtual function for evaluating the cost of moving on stairs.
	virtual int16 evaluateStairs(
	    const TilePoint &testPt,
	    Direction moveDir,
	    Direction stairDir,
	    int16 baseAltitute,
	    int16 upperAltitude) = 0;

	//  Virtual function for evaluating the cost of moving from the
	//  current center location to the specified coordinates.
	virtual int16 evaluateMove(const TilePoint &testPt, uint8 testPlatform) = 0;

	// NEW added by Evan 12/3
	virtual bool _timeLimitExceeded();

};

/* ===================================================================== *
   DestinationPathRequest Class
 * ===================================================================== */

//  This class is used to request a path leading to a specified
//  _destination.
class DestinationPathRequest : public PathRequest {
protected:
	TilePoint           _destination;    // The _destination of the path
	uint8               _destPlatform;   // The _destination platform

	//  These static members are initialized when the path request
	//  becomes the current active request being serviced.
	static StaticTilePoint _targetCoords;   // The current _destination coordinates
	// quantized to the nearest tile
	// center.
	static uint8        _targetPlatform;
	static int16        _bestDist,       // The distance from the target of
	       // the best cell visited so far.
	       _centerCost;     // The distance from the target of
	// the current center coordinates.
public:
	DestinationPathRequest(Actor *a, int16 howSmart);

	//  Initialize the static data members for this path request.
	void initialize() override;

	//  Set and evaluate a new center location.
	bool setCenter(
	    const TilePoint &_baseTileCoords,
	    const QueueItem &qi) override;

	bool validMove(const TilePoint &testPt) override;

	//  Evaluate the cost of travelling on these stairs
	int16 evaluateStairs(
	    const TilePoint &testPt,
	    Direction moveDir,
	    Direction stairDir,
	    int16 baseAltitude,
	    int16 upperAltitude) override;

	//  Evaluate the cost of the specified move
	int16 evaluateMove(const TilePoint &testPt, uint8 testPlatform) override;
};

/* ===================================================================== *
   WanderPathRequest Class
 * ===================================================================== */

class WanderPathRequest : public PathRequest {
protected:
	bool                _tethered;       //  Flag indicating if there is a
	//  tether on this path

	//  Tether coordinates
	int16               _tetherMinU,
	                    _tetherMinV,
	                    _tetherMaxU,
	                    _tetherMaxV;

	//  These static members are initialized when the path request
	//  becomes the current active request being serviced.
	static StaticTilePoint _startingCoords; // The actor's location at the
	// beginning of the service.
	static int16        _bestDist,       // The distance from the target of
	       // the best cell visited so far.
	       _centerCost;     // The distance from the target of
	// the current center coordinates.

public:
	//  Constructor
	WanderPathRequest(Actor *a, int16 howSmart);

	//  Initialize the static data members
	void initialize() override;

	//  Set and evaluate a new center location.
	bool setCenter(
	    const TilePoint &_baseTileCoords,
	    const QueueItem &qi) override;

	//  Determine if point is within the tether region if there is a
	//  tether
	bool validMove(const TilePoint &testPt) override;

	//  Evaluate the cost of moving on the specified stairs.
	int16 evaluateStairs(
	    const TilePoint &testPt,
	    Direction moveDir,
	    Direction stairDir,
	    int16 baseAltitude,
	    int16 upperAltitude) override;

	//  Evaluate the cost of moving from the current center location
	//  to the specified location.
	int16 evaluateMove(const TilePoint &testPt, uint8 testPlatform) override;
};

/* ===================================================================== *
                            Globals
 * ===================================================================== */

PathRequest                 *currentRequest = nullptr;

static PathTilePosArray     *pathTileArray;
static PathSubMetaFlags     _subMetaFlags;

static MaskComputer         *maskComp;

static PriorityQueue<QueueItem, 192> *queue;
static PathArray            *cellArray;

static TileRegion           *objectVolumeArray;

struct VolumeLookupNode {
	VolumeLookupNode        *next;
	TileRegion              *volume;
};

static VolumeLookupNode     volumeLookupNodePool[256];
static VolumeLookupNode     *volumeLookupTable[searchDiameter][searchDiameter];

TilePoint *PathRequest::_path = nullptr;
int16           PathRequest::_pathLength;

StaticTilePoint PathRequest::_baseCoords = {0, 0, 0},
                PathRequest::_baseTileCoords = {0, 0, 0},
                PathRequest::_centerPt = {0, 0, 0},      // The current center coordinates
                PathRequest::_bestLoc = {0, 0, 0};       // The best cell coordinates,
// currently visited
uint8           PathRequest::_centerPlatform,
                PathRequest::_bestPlatform;

int16           PathRequest::_fetchRadius;

int32           PathRequest::_firstTick,
                PathRequest::_timeLimit;

DirMaskGroup    *PathRequest::_dirMasks = nullptr;

PathTileRegion  *PathRequest::_tileArray = nullptr;

StaticTilePoint DestinationPathRequest::_targetCoords = {0, 0, 0};
uint8           DestinationPathRequest::_targetPlatform;
int16           DestinationPathRequest::_bestDist,
                DestinationPathRequest::_centerCost;

StaticTilePoint WanderPathRequest::_startingCoords = {0, 0, 0};
int16           WanderPathRequest::_bestDist,
                WanderPathRequest::_centerCost;

/* ===================================================================== *
   PathQueue member functions
 * ===================================================================== */

static void push(
    const   TilePoint &tp,
    uint8   platform,
    int     cost,
    int     direction,
    int8    platformDelta) {
	assert(cellArray != nullptr);

	PathCell        *cellPtr;
	bool            newCell;
	QueueItem       newItem;

	//  Don't search beyond map edges
	if (tp.u < 1 || tp.u >= searchDiameter - 1
	        ||  tp.v < 1 || tp.v >= searchDiameter - 1)
		return;

	cellPtr = cellArray->makeCell(platform, tp.u, tp.v, &newCell);

	assert(cellPtr != nullptr);

	//  If the cell is already visited, only
	//  update it if it was less cost to get here.
	if (!newCell && cellPtr->cost <= cost) return;

	newItem.u = tp.u;                       // coords of this point
	newItem.v = tp.v;                       //
	newItem.z = tp.z;
	newItem.platform = platform;
	newItem.cost = cost;
	newItem.direction = direction;
	newItem.pad = 0;

	if (queue->insert(newItem)) {
		cellPtr->direction = direction;
		cellPtr->platformDelta = platformDelta;
		cellPtr->cost = cost;
		cellPtr->height = tp.z;
	} else {
		if (newCell)
			cellArray->deleteCell(platform, tp.u, tp.v);
	}
}


/* ===================================================================== *
   Member Functions
 * ===================================================================== */

/* ===================================================================== *
   PathRequest Class
 * ===================================================================== */

PathRequest::PathRequest(Actor *a, int16 howSmart) {
	_actor       = a;
	_smartness   = howSmart;
	_mTask       = _actor->_moveTask;
	_flags       = _mTask->_flags & MotionTask::kMfRequestRun ? run : 0;

	if (_path == nullptr)
		_path = new TilePoint[kPathSize]();

	_mTask->_pathFindTask = this;
}

void PathRequest::seedStartingCells(const TilePoint &startingCoords, uint8 pCross) {
	int minTileRegU, minTileRegV, maxTileRegU, maxTileRegV, curTileRegU, curTileRegV;
	//  Compute the actor's tile region
	minTileRegU = (startingCoords.u - pCross) >> kTileUVShift;
	minTileRegV = (startingCoords.v - pCross) >> kTileUVShift;
	maxTileRegU = (startingCoords.u + pCross + kTileUVMask) >> kTileUVShift;
	maxTileRegV = (startingCoords.v + pCross + kTileUVMask) >> kTileUVShift;

	for (curTileRegU = minTileRegU; curTileRegU < maxTileRegU; curTileRegU++) {
		for (curTileRegV = minTileRegV; curTileRegV < maxTileRegV; curTileRegV++) {
			TilePoint quantizedCoords, offsetVector;
			uint8 platform;
			int16 dist, zDist, cost;

			//  Quantize this tile position to the tile center
			quantizedCoords.u = (curTileRegU << kTileUVShift) + kTileUVSize / 2;
			quantizedCoords.v = (curTileRegV << kTileUVShift) + kTileUVSize / 2;
			quantizedCoords.z = startingCoords.z;
			quantizedCoords.z = tileSlopeHeight(quantizedCoords, _actor, nullptr, &platform);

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
			push(TilePoint(curTileRegU - _baseTileCoords.u, curTileRegV - _baseTileCoords.v,
						   quantizedCoords.z),
				 platform, cost, kDirInvalid, 0);
		}
	}
}

static bool registerObstacleVolume(TileRegion *objRegion, int &nextAvailableLookupNode) {
	int curTileRegU, curTileRegV, minTileRegU, minTileRegV, maxTileRegU, maxTileRegV;
	//  Compute the tile region which this object overlays
	minTileRegU = MAX(objRegion->min.u >> kTileUVShift, 0);
	maxTileRegU = MIN((objRegion->max.u + kTileUVMask) >> kTileUVShift, searchDiameter);
	minTileRegV = MAX(objRegion->min.v >> kTileUVShift, 0);
	maxTileRegV = MIN((objRegion->max.v + kTileUVMask) >> kTileUVShift, searchDiameter);

	for (curTileRegU = minTileRegU; curTileRegU < maxTileRegU; curTileRegU++) {
		assert(curTileRegU >= 0 && curTileRegU < searchDiameter);

		for (curTileRegV = minTileRegV; curTileRegV < maxTileRegV; curTileRegV++) {
			assert(curTileRegV >= 0 && curTileRegV < searchDiameter);

			VolumeLookupNode *node;
			VolumeLookupNode **tablePtrPtr;

			//  Get the next lookup node
			node = &volumeLookupNodePool[nextAvailableLookupNode++];
			tablePtrPtr = &volumeLookupTable[curTileRegU][curTileRegV];

			//  Link into lookup table
			node->volume = objRegion;
			node->next = *tablePtrPtr;
			*tablePtrPtr = node;

			if (nextAvailableLookupNode >= ARRAYSIZE(volumeLookupNodePool))
				return false;
		}
	}
	return true;
}

void PathRequest::collectObstacleVolumes() {
	int objectVolumes = 0, nextAvailableLookupNode = 0;
	RegionalObjectIterator  iter(
	    currentWorld,
	    _baseCoords,
	    TilePoint(
	        _baseCoords.u
	        + (searchCenter << kTileUVShift) * 2,
	        _baseCoords.v
	        + (searchCenter << kTileUVShift) * 2,
	        0));
	GameObject *obj = nullptr;

	for (iter.first(&obj);
	        obj != nullptr;
	        iter.next(&obj)) {
		TilePoint       objLoc = obj->getLocation() - _baseCoords;
		ProtoObj        *objProto = obj->proto();
		TileRegion      *objRegion = &objectVolumeArray[objectVolumes];
		uint8 poCross = objProto->crossSection;

		//  Obviously, we shouldn't block ourselves.
		if (obj == _actor || obj->isInvisible()) continue;

		//  Dead corpses and invisible actors are not considered
		//  obstacles.
		if (isActor(obj)
		        && (((Actor *)obj)->isDead()
		            || ((Actor *)obj)->hasEffect(kActorInvisible)))
			continue;

		//  Compute the objects volume
		objRegion->min.u = objLoc.u - poCross;
		objRegion->min.v = objLoc.v - poCross;
		objRegion->min.z = objLoc.z;
		objRegion->max.u = objLoc.u + poCross;
		objRegion->max.v = objLoc.v + poCross;
		objRegion->max.z = objLoc.z + objProto->height;

		if (!registerObstacleVolume(objRegion, nextAvailableLookupNode))
			break;

		if (++objectVolumes >= kObjectVolumeArraySize) break;
	}
}

void PathRequest::initialize() {
	ProtoObj *proto = _actor->proto();
	TilePoint startingCoords = _actor->getLocation();
	int uCoord, vCoord;
	uint8 pCross = proto->crossSection;

	_firstTick = gameTime, _timeLimit = /*flags & run ? kTicksPerSecond / 4 :*/ kTicksPerSecond;

	_fetchRadius = ((kTileUVSize / 2 + pCross) >> kTileUVShift) + 1;

	_dirMasks = maskComp->computeMask(pCross);

	//  Set the best location to the starting location
	_bestLoc.set(Nowhere.u, Nowhere.v, Nowhere.z);

	//  Calculate where search cells will be projected onto map
	_baseTileCoords.u = (startingCoords.u >> kTileUVShift) - searchCenter;
	_baseTileCoords.v = (startingCoords.v >> kTileUVShift) - searchCenter;
	_baseTileCoords.z = 0;

	_baseCoords.u = _baseTileCoords.u << kTileUVShift;
	_baseCoords.v = _baseTileCoords.v << kTileUVShift;
	_baseCoords.z = 0;

	//  Clear the priority queue
	queue->clear();

	//  Initialize the tile array
	_tileArray->init(_actor->getMapNum(),
					 TilePoint(_baseTileCoords.u - 2, _baseTileCoords.v - 2, 0),
					 TilePoint(searchDiameter + 4, searchDiameter + 4, 0),
					 (PathTilePosInfo *)pathTileArray, _subMetaFlags);

	for (uCoord = 0; uCoord < searchDiameter; uCoord++) {
		for (vCoord = 0; vCoord < searchDiameter; vCoord++)
			volumeLookupTable[uCoord][vCoord] = nullptr;
	}

	collectObstacleVolumes();

	seedStartingCells(startingCoords, pCross);
}

TilePoint *PathRequest::collectResultVertices(TilePoint *begin, TilePoint *res) {
	Direction prevDir = kDirInvalid;
	int16 prevHeight = 0;
	TilePoint coords;
	PathCell *cell;
	for (;;) {
		int16 reverseDir;

		cell = cellArray->getCell(_bestPlatform, _bestLoc.u, _bestLoc.v);
		assert(cell != nullptr);

		if (cell->direction == kDirInvalid)
			break;

		if (cell->direction != prevDir || ABS(cell->height - prevHeight) > kMaxStepHeight) {
			if (res <= begin)
				break;

			coords.u = (_bestLoc.u << kTileUVShift) + _baseCoords.u + kTileUVSize / 2;
			coords.v = (_bestLoc.v << kTileUVShift) + _baseCoords.v + kTileUVSize / 2;
			coords.z = cell->height;
			*--res = coords;

			prevDir = cell->direction;
			prevHeight = cell->height;
		}

		reverseDir = (cell->direction + 4) & 0x07;
		_bestLoc += tDirTable2[reverseDir];
		assert(_bestLoc.u >= 0 && _bestLoc.u < searchDiameter);
		assert(_bestLoc.v >= 0 && _bestLoc.v < searchDiameter);
		_bestPlatform -= cell->platformDelta;
		assert(_bestPlatform < kMaxPlatforms);
	}
	return res;
}

int16 PathRequest::buildResultPath() {
	Direction prevDir;
	int16 prevHeight = 0, stepCount = 0;
	TilePoint *resultSteps = _path, coords, *res;
	PathCell *cell;
	static TilePoint tempResult[32];
	if (_bestLoc == Nowhere)
		return 0;
	cell = cellArray->getCell(_bestPlatform, _bestLoc.u, _bestLoc.v);
	assert(cell != nullptr);

	if (cell->direction == kDirInvalid) {
		_flags |= completed;
		return 0;
	}
	res = &tempResult[ARRAYSIZE(tempResult)];

	prevDir = kDirInvalid;

	res = collectResultVertices(tempResult, res);

	if (resultSteps) {
		while (stepCount < kPathSize && res < &tempResult[ARRAYSIZE(tempResult)]) {
			*resultSteps++ = *res++;
			stepCount++;
		}
	}

	return stepCount;
}

void PathRequest::finish() {
	debugC(2, kDebugPath, "Finishing Path Request: %p", (void *)this);

	const int16 stepCount = buildResultPath();

	_pathLength = stepCount;

	if (_mTask->_pathFindTask == this && _mTask->isWalk()) {
		memcpy(_mTask->_pathList, _path, _pathLength * sizeof(_path[0]));
		_mTask->_pathCount = _pathLength;
		_mTask->_pathIndex = 0;
		_mTask->_flags |= MotionTask::kMfReset;
		if (_flags & completed) _mTask->_flags |= MotionTask::kMfFinalPath;
		_mTask->_pathFindTask = nullptr;
	}
}

void PathRequest::abortReq() {
	debugC(4, kDebugPath, "Aborting Path Request: %p", (void *)this);

	if (_mTask && _mTask->_pathFindTask == this)
		_mTask->_pathFindTask = nullptr;
}

void PathRequest::fetchForwardTiles(const QueueItem &qi) {
	switch (qi.direction) {
	case 0:
		_tileArray->fetchTileSection(TilePoint(qi.u + _fetchRadius, qi.v - _fetchRadius, 0) +
		                                 _baseTileCoords,
		                             TilePoint(1, _fetchRadius << 1, 0));
		// fall through
	case 1:
		_tileArray->fetchTileSection(TilePoint(qi.u - _fetchRadius, qi.v + _fetchRadius, 0) +
		                                 _baseTileCoords,
		                             TilePoint((_fetchRadius << 1) + 1, 1, 0));
		break;
	case 2:
		_tileArray->fetchTileSection(TilePoint(qi.u - _fetchRadius + 1, qi.v + _fetchRadius, 0) +
		                                 _baseTileCoords,
		                             TilePoint(_fetchRadius << 1, 1, 0));
		// fall through
	case 3:
		_tileArray->fetchTileSection(TilePoint(qi.u - _fetchRadius, qi.v - _fetchRadius, 0) +
		                                 _baseTileCoords,
		                             TilePoint(1, (_fetchRadius << 1) + 1, 0));
		break;
	case 4:
		_tileArray->fetchTileSection(TilePoint(qi.u - _fetchRadius, qi.v - _fetchRadius + 1, 0) +
		                                 _baseTileCoords,
		                             TilePoint(1, _fetchRadius << 1, 0));
		// fall through
	case 5:
		_tileArray->fetchTileSection(TilePoint(qi.u - _fetchRadius, qi.v - _fetchRadius, 0) +
		                                 _baseTileCoords,
		                             TilePoint((_fetchRadius << 1) + 1, 1, 0));
		break;
	case 6:
		_tileArray->fetchTileSection(TilePoint(qi.u - _fetchRadius, qi.v - _fetchRadius, 0) +
		                                 _baseTileCoords,
		                             TilePoint(_fetchRadius << 1, 1, 0));
		// fall through
	case 7:
		_tileArray->fetchTileSection(TilePoint(qi.u + _fetchRadius, qi.v - _fetchRadius, 0) +
		                                 _baseTileCoords,
		                             TilePoint(1, (_fetchRadius << 1) + 1, 0));
	}
}

static bool pathVolumesOverlap(const TileRegion &actorVolume, const TileRegion *trv) {
	return trv->min.u < actorVolume.max.u && actorVolume.min.u < trv->max.u &&
		   trv->min.v < actorVolume.max.v && actorVolume.min.v < trv->max.v &&
		   trv->min.z < actorVolume.max.z && actorVolume.min.z + kMaxStepHeight < trv->max.z;
}

bool PathRequest::blockedByObject(const TileRegion &actorVolume, int u, int v) {
	for (VolumeLookupNode *node = volumeLookupTable[u - _baseTileCoords.u][v - _baseTileCoords.v];
	     node != nullptr; node = node->next) {
		TileRegion *trv = node->volume;
		//  Check for volume intersection
		if (pathVolumesOverlap(actorVolume, trv))
			return true;
	}
	return false;
}

static bool stairShape(const PathTileInfo &pti, uint8 &stairDir, int16 &stairHeight) {
	uint8 *cornerHeight = pti.surfaceTile->attrs.cornerHeight;

	//  Determine the direction and upper altitude of the
	//  stairs

	if (*((uint16 *)&cornerHeight[0]) == 0) {
		stairDir = 1;
		stairHeight = pti.surfaceHeight + cornerHeight[2];
	} else if (*((uint16 *)&cornerHeight[1]) == 0) {
		stairDir = 3;
		stairHeight = pti.surfaceHeight + cornerHeight[3];
	} else if (*((uint16 *)&cornerHeight[2]) == 0) {
		stairDir = 5;
		stairHeight = pti.surfaceHeight + cornerHeight[0];
	} else if (cornerHeight[0] == 0 && cornerHeight[3] == 0) {
		stairDir = 7;
		stairHeight = pti.surfaceHeight + cornerHeight[1];
	} else
		return false;

	return true;
}

static bool permitsStairDirection(uint8 stairDir, int32 dir) {
	if (stairDir == 1 || stairDir == 5)
		return dir != 3 && dir != 7;
	if (stairDir == 3 || stairDir == 7)
		return dir != 1 && dir != 5;
	return true;
}

static bool stairDirection(const PathTileInfo &pti, int32 dir, uint8 &stairDir,
						   int16 &stairHeight) {
	if (!stairShape(pti, stairDir, stairHeight))
		return false;

	return permitsStairDirection(stairDir, dir);
}

bool PathRequest::sweepMaskCells(const PointMask &ptMask, const TileRegion &maskReg,
								 const TileRegion &actorVolume, NeighborScan &scan) {
	int u, v;
	uint8 maskU, maskV;
	int16 aph = _actor->proto()->height;
	for (u = maskReg.min.u, maskU = 0; u < maskReg.max.u; u++, maskU++) {
		PathTilePosInfo *arrRow =
			&_tileArray->_array[(u - _tileArray->_origin.u) * _tileArray->_area.v];

		for (v = maskReg.min.v, maskV = 0; v < maskReg.max.v; v++, maskV++) {
			if (blockedByObject(actorVolume, u, v))
				return false;

			scan.terrain |=
				tileTerrain(&arrRow[v - _tileArray->_origin.v], ptMask.mask[(maskU << 2) | maskV],
							scan.point.z, scan.point.z + aph);
		}
	}
	return true;
}

bool PathRequest::sweepNeighbor(int32 dir, const TilePoint &centerTileCoords, NeighborScan &scan) {
	ProtoObj *proto = _actor->proto();
	const uint8 pCross = proto->crossSection;
	DirMask &dMask = (*_dirMasks)[dir];
	int16 prevZ = _centerPt.z;
	for (int d = 0; d < 4; d++) {
		PointMask &ptMask = dMask[d];
		TileRegion maskReg, actorVolume;

		maskReg.min.u = centerTileCoords.u + ptMask.offset.u;
		maskReg.max.u = maskReg.min.u + ptMask.size.u;
		maskReg.min.v = centerTileCoords.v + ptMask.offset.v;
		maskReg.max.v = maskReg.min.v + ptMask.size.v;

		scan.point.u += tDirTable[dir].u;
		scan.point.v += tDirTable[dir].v;
		scan.point.z = tileSlopeHeight(*_tileArray, scan.point, _actor, &scan.tile, &scan.platform);

		//  Determine if elevation change is too great
		if (ABS(scan.point.z - prevZ) <= kMaxStepHeight)
			prevZ = scan.point.z;
		else
			return false;

		//  Compute the actor's volume at this point relative to
		//  the base of the search region
		actorVolume.min.u = scan.point.u - _baseCoords.u - pCross;
		actorVolume.max.u = actorVolume.min.u + pCross * 2;
		actorVolume.min.v = scan.point.v - _baseCoords.v - pCross;
		actorVolume.max.v = actorVolume.min.v + pCross * 2;
		actorVolume.min.z = scan.point.z;
		actorVolume.max.z = scan.point.z + proto->height;

		if (!sweepMaskCells(ptMask, maskReg, actorVolume, scan))
			return false;
	}

	return true;
}

void PathRequest::visitNeighbor(const QueueItem &qi, int32 dir, const TilePoint &centerTileCoords) {
	static const uint8 costTable[] = {4, 10, 12, 16, 12, 10, 4, 0, 4, 10, 12, 16, 12, 10, 4, 0};
	const auto *tDir = &tDirTable2[dir];
	if (!validMove(_centerPt + tDirTable3[dir]))
		return;

	int32 cost;
	NeighborScan scan;
	scan.point = _centerPt;
	if (!sweepNeighbor(dir, centerTileCoords, scan))
		return;
	const auto &testPt = scan.point;
	const auto &pti = scan.tile;
	const auto testPlatform = scan.platform;
	const auto terrain = scan.terrain;

	if (terrain & (kTerrainImpassable | kTerrainRaised))
		return;

	//  determine the height of the center of the tile
	//  that we're testing.

	//  Assign costs based on the direction of travel

	if (terrain & kTerrainSlow) {
		cost = dir & 1 ? straightHardCost : diagHardCost;
	} else if (terrain & kTerrainAverage) {
		cost = dir & 1 ? straightNormalCost : diagNormalCost;
	} else {
		cost = dir & 1 ? straightEasyCost : diagEasyCost;
	}

	//  We must treat stairs as a special case

	if (pti.surfaceTile != nullptr && (pti.surfaceTile->combinedTerrainMask() & kTerrainStair)) {
		uint8 stairDir;
		int16 stairHeight;
		if (!stairDirection(pti, dir, stairDir, stairHeight))
			return;

		//  Add any additional costs for travelling on these
		//  stairs.
		cost += evaluateStairs(testPt, dir, stairDir, pti.surfaceHeight, stairHeight);

	}

	//  Assign additional costs based on having to travel
	//  uphill or having to jump down steep slopes
	else if (testPt.z > _centerPt.z || testPt.z < _centerPt.z - 12) {
		cost += ((testPt.z - _centerPt.z) * (testPt.z - _centerPt.z)) >> 5;
	}

	//  If the drop-off is too much, then don't go there!
	//  (i.e. don't jmup off of cliffs). Also we can
	//  only climb steps below a certain height.

	//			if (   testPt.z < _centerPt.z - kMaxJumpStep
	//				||    testPt.z > _centerPt.z + kMaxStepHeight)
	//					return;

	//  Turns are expensive, the sharper turns are more so.

	cost +=
	    costTable[7 + dir - (qi.direction != kDirInvalid ? qi.direction : _actor->_currentFacing)];

#if VISUAL1
	TPLine(_centerPt, testPt);
#endif
	//  Determine the final cost of moving to this cell
	cost = clamp(0L, (int32)qi.cost + (int32)cost + (int32)evaluateMove(testPt, testPlatform),
	             (int32)maxint16);

	//  Cost should never be less than previous cost
	cost = MAX<int16>(cost, qi.cost);

	//  Push the new point onto the queue->

	push(TilePoint(qi.u + tDir->u, qi.v + tDir->v, testPt.z), testPlatform, cost, dir,
	     testPlatform - _centerPlatform);
	assert(cellArray->getCell(_centerPlatform, qi.u, qi.v) != nullptr);
}

PathResult PathRequest::findPath() {
 if(_flags & aborted)return pathAborted;
	assert(cellArray != nullptr);


	ProtoObj        *proto = _actor->proto();
	QueueItem       qi;
	uint8 pCross = proto->crossSection;

	debugC(4, kDebugPath, "Finding Path for %p: pCross = %d", (void *)this, pCross);

	if (_flags & aborted) return pathAborted;

	int32 lastTick_ = gameTime;

	while (queue->remove(qi)) {
		assert(cellArray->getCell(qi.platform, qi.u, qi.v) != nullptr);
		assert(qi.u >= 1 && qi.u < searchDiameter - 1);
		assert(qi.v >= 1 && qi.v < searchDiameter - 1);

		TilePoint   centerTileCoords;
		int32       i,
		            dir,
		            endDir;


		//  Limit the total path length to avoid maze-solving
		if (qi.cost > _smartness) continue;

		//  Set a new center and determine if we're done
		if (setCenter(_baseTileCoords, qi)) return pathDone;

		//  Calculate the coordinates of the center in tiles
		centerTileCoords.u = qi.u + _baseTileCoords.u;
		centerTileCoords.v = qi.v + _baseTileCoords.v;
		centerTileCoords.z = 0;

		if (qi.direction == kDirInvalid) {
			//  If this is the starting position, check all directions
			i = dir = 0;
			endDir = 8;

			_tileArray->fetchTileSection(
			    TilePoint(qi.u - _fetchRadius, qi.v - _fetchRadius, 0)
			    +   _baseTileCoords,
			    TilePoint(
			        (_fetchRadius << 1) + 1,
			        (_fetchRadius << 1) + 1,
			        0));
		} else {
			//  Check only the forward directions
			i = dir = (qi.direction + 6) & 0x7;
			endDir = i + 5;

			fetchForwardTiles(qi);
		}

		for (; i < endDir; dir = (++i & 0x7)) {
			visitNeighbor(qi, dir, centerTileCoords);
		}

		if ((gameTime - lastTick_) >= 4) {         // JEFFKLUDGE
			if (_timeLimitExceeded())
				return pathDone;
		}
	}

	return pathDone;
}

//-------------------------------------------------------------------
// Path finder time management:
//   Originally all requests had a time limit of 72 and IQ of 400
//   I have rewired it to use an IQ of 400 for player actors, and
//   100 for NPCs. That IQ also affects the time limit now. Players
//   will generally get (72/2)+(400/10) or 76 ticks. NPCs will
//   usually get (72/2)+(100/10) or 46 ticks.


bool PathRequest::_timeLimitExceeded() {
#ifdef OLD_PATHFINDER_TIME_MGMT
	return (gameTime - _firstTick >= _timeLimit);
#else
	int32 cutoff = _smartness / (queue->getCount() ? 5 : 8);
	return (gameTime - _firstTick >= cutoff);
#endif
}


/* ===================================================================== *
   DestinationPathRequest Class
 * ===================================================================== */

DestinationPathRequest::DestinationPathRequest(Actor *a, int16 howSmart) :
	PathRequest(a, howSmart) {
	//  Quantize the target destination to the nearest tile center.
	_mTask->_finalTarget.u = (_mTask->_finalTarget.u & ~kTileUVMask) + kTileUVSize / 2;
	_mTask->_finalTarget.v = (_mTask->_finalTarget.v & ~kTileUVMask) + kTileUVSize / 2;
	_mTask->_finalTarget.z =  tileSlopeHeight(
	                            _mTask->_finalTarget,
	                            a,
	                            nullptr,
	                            &_destPlatform);

	_destination = _mTask->_finalTarget;
}

//  Initialize the static data members
void DestinationPathRequest::initialize() {
	debugC(2, kDebugPath, "Initializing Path Request: %p", (void *)this);

	PathRequest::initialize();

	//  Initialize _bestDist to the highest possible value.
	_bestDist = maxint16;

	//  Quantize the target coordinates to the nearest tile center.
	_targetCoords.u = (_destination.u & ~kTileUVMask) + kTileUVSize / 2;
	_targetCoords.v = (_destination.v & ~kTileUVMask) + kTileUVSize / 2;
	_targetCoords.z = _destination.z;
	_targetPlatform = _destPlatform;
}

//  Set and evaluate a new center location.
bool DestinationPathRequest::setCenter(
    const TilePoint &baseTileCoords_,
    const QueueItem &qi) {
	int16       dist,
	            zDist,
	            platDiff;
	TilePoint   targetDelta;

	//  Calculate the center coordinates.
	calcCenterPt(baseTileCoords_, qi);

	//  Determine the target vector in order to calculate distance.
	targetDelta = (_targetCoords - _centerPt);
	dist = targetDelta.quickHDistance();
	zDist = ABS(targetDelta.z);
	platDiff = ABS(_centerPlatform - _targetPlatform);
	_centerCost = dist + zDist * (platDiff + 1);

	//  Determine if this location is closer than any location we have
	//  previously visited.
	if (_centerCost < _bestDist) {
		//  Save closest point encountered.

		_bestLoc.u = qi.u;
		_bestLoc.v = qi.v;
		_bestLoc.z = qi.z;
		_bestPlatform = qi.platform;
		_bestDist = _centerCost;

		//  If we're at target square, then we're done!
		if (dist == 0 && zDist <= kMaxStepHeight) {
			_flags |= PathRequest::completed;

			//  Return true to indicate that the path finding is done.
			return true;
		}
	}

	return false;
}

bool DestinationPathRequest::validMove(const TilePoint &) {
	return true;
}

//  Evaluate the cost of moving on the specified stairs in the specified
//  direction
int16 DestinationPathRequest::evaluateStairs(
    const TilePoint &testPt,    //  Coordinates of location we are testing
    Direction moveDir,          //  Direction of movement
    Direction stairDir,         //  Direction of up stairs
    int16 baseAltitude,         //  Altitude of bottom of the stairs
    int16 upperAltitude) {      //  Altitude of the top of the stairs
	int16   cost = 0;

	//  Determine if the stairs are going towards the
	//  altitude of the target coordinates.  If not, assign
	//  additional costs.

	if (_targetCoords.z >= upperAltitude) {
		if (moveDir != stairDir) {
			cost = ((testPt.z - _centerPt.z)
			        * (testPt.z - _centerPt.z)) >> 4;
		}
	} else if (_targetCoords.z <= baseAltitude) {
		if (moveDir == stairDir) {
			cost = ((testPt.z - _centerPt.z)
			        * (testPt.z - _centerPt.z)) >> 4;
		}
	}

	return cost;
}

//  Evaluate the cost of moving to the specified point from the
//  current center location.
int16 DestinationPathRequest::evaluateMove(
    const TilePoint &testPt,
    uint8           testPlatform) {
	int16       dist,
	            zDist,
	            platDiff;
	TilePoint   targetDelta;

	//  Determine the target vector of the specified coordinates, in
	//  order to calculate the distance.
	targetDelta = _targetCoords - testPt;
	dist = targetDelta.quickHDistance();
	zDist = ABS(targetDelta.z);
	platDiff = ABS(testPlatform - _targetPlatform);

	return (dist + zDist * (platDiff + 1) - _centerCost) >> 2;
}

/* ===================================================================== *
   WanderPathRequest Class
 * ===================================================================== */

WanderPathRequest::WanderPathRequest(
    Actor *a,
    int16 howSmart) :
	PathRequest(a, howSmart) {
	if (_mTask->_flags & MotionTask::kMfTethered) {
		_tethered = true;
		_tetherMinU = _mTask->_tetherMinU;
		_tetherMinV = _mTask->_tetherMinV;
		_tetherMaxU = _mTask->_tetherMaxU;
		_tetherMaxV = _mTask->_tetherMaxV;
	} else {
		_tethered = false;
		_tetherMinU = _tetherMinV = _tetherMaxU = _tetherMaxV = 0;
	}
}

//  Initialize the static data members
void WanderPathRequest::initialize() {
	PathRequest::initialize();

	//  Initialize _bestDist to zero.
	_bestDist = 0;
	_startingCoords.set(_actor->getLocation().u,
	                    _actor->getLocation().v,
	                    _actor->getLocation().z);
}


//  Set and evaluate a new center location.
bool WanderPathRequest::setCenter(
    const TilePoint &baseTileCoords_,
    const QueueItem &qi) {
	int16       dist,
	            zDist;
	TilePoint   movementDelta;

	//  Calculate the center coordinates.
	calcCenterPt(baseTileCoords_, qi);

	//  Determine the movement vector in order to calculate distance.
	movementDelta = (_startingCoords - _centerPt);
	dist = movementDelta.quickHDistance();
	zDist = ABS(movementDelta.z);
	_centerCost = dist + zDist;

	//  Determine if this location is farther than any location we have
	//  previously visited.
	if (_centerCost > _bestDist) {
		//  Save farthest point encountered.

		_bestLoc.u = qi.u;
		_bestLoc.v = qi.v;
		_bestLoc.z = qi.z;
		_bestPlatform = qi.platform;
		_bestDist = _centerCost;
	}

	return false;
}

bool WanderPathRequest::validMove(const TilePoint &testPt) {
	return      !_tethered
	            || (testPt.u >= _tetherMinU
	                &&  testPt.u < _tetherMaxU
	                &&  testPt.v >= _tetherMinV
	                &&  testPt.v < _tetherMaxV);
}

//  There will be no additional costs for travelling on stairs
int16 WanderPathRequest::evaluateStairs(
    const TilePoint &,
    Direction,
    Direction,
    int16,
    int16) {
	return 0;
}

//  Evaluate the cost of moving to the specified point from the
//  current center location.
int16 WanderPathRequest::evaluateMove(const TilePoint &testPt, uint8) {
	int16       dist,
	            zDist;
	TilePoint   movementDelta;

	//  Determine the movement vector of the specified coordinates, in
	//  order to calculate the distance.
	movementDelta = _startingCoords - testPt;
	dist = movementDelta.quickHDistance();
	zDist = ABS(movementDelta.z) >> 1;

	return (_centerCost - (dist + zDist)) >> 1;
}

void runPathFinder() {
	if (currentRequest == nullptr && !g_vm->_pathQueue.empty()) {
		currentRequest = g_vm->_pathQueue.front();
		g_vm->_pathQueue.pop_front();
		currentRequest->initialize();
	}

	if (currentRequest != nullptr) {
		PathResult  result;

		result = currentRequest->findPath();

		if (result != pathNotDone) {
			if (result == pathDone)
				currentRequest->finish();
			else
				currentRequest->abortReq();

			delete currentRequest;
			currentRequest = nullptr;

			cellArray->reset();
		}
	}
}

void addPathRequestToQueue(PathRequest *pr) {
	Actor *a = pr->_actor;
	Actor *centerActor = getCenterActor();
	if (a == centerActor) {
		g_vm->_pathQueue.push_front(pr);
		return;
	}
	if (!isPlayerActor(a)) {
		g_vm->_pathQueue.push_back(pr);
		return;
	}
	auto it = g_vm->_pathQueue.begin();
	for (; it != g_vm->_pathQueue.end(); ++it) {
		Actor *prActor = (*it)->_actor;
		if (prActor != centerActor || !isPlayerActor(prActor))
			break;
	}
	if (it != g_vm->_pathQueue.end())
		g_vm->_pathQueue.insert(it, pr);
	else
		g_vm->_pathQueue.push_back(pr);
}

void RequestPath(MotionTask *mTask, int16 _smartness) {
	DestinationPathRequest      *pr;
	Actor                       *a = (Actor *)mTask->_object;

	if ((pr = new DestinationPathRequest(a, _smartness)) != nullptr)
		addPathRequestToQueue(pr);
}

void RequestWanderPath(MotionTask *mTask, int16 _smartness) {
	WanderPathRequest           *pr;
	Actor                       *a = (Actor *)mTask->_object;

	if ((pr = new WanderPathRequest(a, _smartness)) != nullptr)
		addPathRequestToQueue(pr);
}

void abortPathFind(MotionTask *mTask) {
	if (mTask->_pathFindTask) {
		PathRequest     *pr = mTask->_pathFindTask;

		if (pr == currentRequest)
			pr->requestAbort();
		else {
   g_vm->_pathQueue.remove(pr);
   delete pr;
  }

		mTask->_pathFindTask = nullptr;
	}
}

/* ===================================================================== *
   A special pathfinder to select a random site reachable from another one.
 * ===================================================================== */

/*  Specs:

    1.  Find a locations which is reachable from 'center', and which
        is between minDist and maxDist tiles away (preferably midway
        between them).
    2.  Terrain cost and direction of travel need not be considered.
    3.  Don't put creatures on top of houses, but do put them
        on top of hills.
    4.  To simplify even further, checking in diagonal directions
        is not needed.
    5.  This routine should probably run synchronously, and therefore
        cannot share the data structures of the real pathfinder.
*/

/* ===================================================================== *
   Path finder management functions
 * ===================================================================== */

void initPathFinder() {
	queue = new PriorityQueue<QueueItem, 192>;
	squeue = new PriorityQueue<QueueItem, 128>;
	objectVolumeArray = new TileRegion[128];

	pathTileArray = (PathTilePosArray *)malloc( sizeof *pathTileArray);
	maskComp = new MaskComputer;
	cellArray = new PathArray;
	PathRequest::_tileArray = new PathTileRegion;
}

void cleanupPathFinder() {
 delete currentRequest;currentRequest=nullptr;
 for(auto request:g_vm->_pathQueue)delete request;
 g_vm->_pathQueue.clear();
	if (pathTileArray) {
		free(pathTileArray);
		pathTileArray = nullptr;
	}
	if (maskComp) {
		delete maskComp;
		maskComp = nullptr;
	}
	if (cellArray != nullptr) {
		delete cellArray;
		cellArray = nullptr;
	}

	delete queue;
	delete squeue;
	delete[] objectVolumeArray;
	delete PathRequest::_tileArray;
}

} // end of namespace Saga2
