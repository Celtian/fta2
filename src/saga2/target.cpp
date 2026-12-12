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
#include "saga2/cmisc.h"
#include "saga2/objects.h"
#include "saga2/target.h"
#include "saga2/actor.h"
#include "saga2/tile.h"

namespace Saga2 {

const int   metaTileUVSize = kTileUVSize * kPlatformWidth;

/* ===================================================================== *
   Target management functions
 * ===================================================================== */

void deleteTarget(Target *t) {
	if (t) delete t;
}

void readTarget(void *mem, Native::InSaveFile *in) {
	int16 type = in->readSint16LE();

	switch (type) {
	case kLocationTarget:
		new (mem) LocationTarget(in);
		break;

	case kSpecificTileTarget:
		new (mem) SpecificTileTarget(in);
		break;

	case kTilePropertyTarget:
		new (mem) TilePropertyTarget(in);
		break;

	case kSpecificMetaTileTarget:
		new (mem) SpecificMetaTileTarget(in);
		break;

	case kMetaTilePropertyTarget:
		new (mem) MetaTilePropertyTarget(in);
		break;

	case kSpecificObjectTarget:
		new (mem)  SpecificObjectTarget(in);
		break;

	case kObjectPropertyTarget:
		new (mem)  ObjectPropertyTarget(in);
		break;

	case kSpecificActorTarget:
		new (mem) SpecificActorTarget(in);
		break;

	case kActorPropertyTarget:
		new (mem) ActorPropertyTarget(in);
		break;
	}
}

void writeTarget(const Target *t, Native::MemoryWriteStreamDynamic *out) {
	out->writeSint16LE(t->getType());

	t->write(out);
}

int32 targetArchiveSize(const Target *t) {
	return sizeof(int16) + t->archiveSize();
}

//  Insert a location into a TargetLocationArray, using a simple
//  insertion sort
// Keep the nearest results in distance order, preserving the order of ties.
template <typename Target>
struct NearestTargetBuffer {
	Target *targets;
	int16 *distances;
	int16 &count;
	int16 capacity;
};

template <typename Target>
static void insertNearestTarget(NearestTargetBuffer<Target> buffer, Target target, int16 distance) {
	auto &[targets, distances, count, capacity] = buffer;
	int16 index = count;
	while (index > 0 && distance < distances[index - 1]) {
		if (index < capacity) {
			targets[index] = targets[index - 1];
			distances[index] = distances[index - 1];
		}
		--index;
	}
	if (index >= capacity)
		return;
	if (count < capacity)
		++count;
	targets[index] = target;
	distances[index] = distance;
}

void insertLocation(const TilePoint &point, int16 distance, TargetLocationArray &array) {
	insertNearestTarget({array.locArray, array.distArray, array.locs, array.size}, point, distance);
}

/* ===================================================================== *
   Target member functions
 * ===================================================================== */

bool Target::isObjectTarget() const {
	return false;
}
bool Target::isActorTarget() const {
	return false;
}

/* ===================================================================== *
   LocationTarget member functions
 * ===================================================================== */

LocationTarget::LocationTarget(Native::SeekableReadStream *stream) {
	debugC(5, kDebugSaveload, "...... LocationTarget");

	//  Restore the targe location
	_loc.load(stream);
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

inline int32 LocationTarget::archiveSize() const {
	return sizeof(_loc);
}

void LocationTarget::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Store the target location
	_loc.write(out);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of target

int16 LocationTarget::getType() const {
	return kLocationTarget;
}

//----------------------------------------------------------------------
//	Virtual function returning the sizeof this target

size_t LocationTarget::size() const {
	return sizeof(*this);
}

//----------------------------------------------------------------------
//	Create a copy of this target at the specified address

void LocationTarget::clone(void *mem) const {
	new (mem) LocationTarget(*this);
}

//----------------------------------------------------------------------
//	Determine if the specified target is equivalent to this target

bool LocationTarget::operator == (const Target &t) const {
	if (t.getType() != kLocationTarget) return false;

	const LocationTarget *targetPtr = (const LocationTarget *)&t;

	return *this == *targetPtr;
}

TilePoint LocationTarget::where(GameWorld *, const TilePoint &) const {
	return _loc;
}

int16 LocationTarget::where(
    GameWorld *,
    const TilePoint &tp,
    TargetLocationArray &tla) const {
	//  Place the target location in the first element of the
	//  array
	tla.locArray[0] = _loc;
	tla.distArray[0] = (tp - _loc).quickHDistance();
	tla.locs = 1;
	return 1;
}

/* ===================================================================== *
   TileTarget member functions
 * ===================================================================== */

template <typename Matches, typename Visit>
static void visitTileTargets(GameWorld *world, const TilePoint &center, Matches matches, Visit visit) {
	TileRegion region;
	region.min.u = (center.u - kMaxTileDist) >> kTileUVShift;
	region.max.u = (center.u + kMaxTileDist - 1 + kTileUVMask) >> kTileUVShift;
	region.min.v = (center.v - kMaxTileDist) >> kTileUVShift;
	region.max.v = (center.v + kMaxTileDist - 1 + kTileUVMask) >> kTileUVShift;

	TileIterator iterator(world->_mapNum, region);
	TilePoint point;
	StandingTileInfo surface;
	for (auto *tile = iterator.first(&point, &surface); tile != nullptr;
	     tile = iterator.next(&point, &surface)) {
		if (!matches(surface))
			continue;

		point.u <<= kTileUVShift;
		point.v <<= kTileUVShift;
		point.u = clamp(point.u, center.u, point.u + kTileUVSize - 1);
		point.v = clamp(point.v, center.v, point.v + kTileUVSize - 1);
		point.z = surface.surfaceHeight;
		const uint16 distance = (point - center).quickHDistance();
		visit(point, distance);
	}
}

TilePoint TileTarget::where(GameWorld *world, const TilePoint &center) const {
	uint16 bestDistance = maxuint16;
	TilePoint best = Nowhere;
	visitTileTargets(world, center, [&](StandingTileInfo &surface) { return isTarget(surface); },
	                 [&](const TilePoint &point, uint16 distance) {
		                 if (distance < bestDistance) {
			                 best = point;
			                 bestDistance = distance;
		                 }
	                 });
	return best;
}

int16 TileTarget::where(GameWorld *world, const TilePoint &center, TargetLocationArray &targets) const {
	visitTileTargets(world, center, [&](StandingTileInfo &surface) { return isTarget(surface); },
	                 [&](const TilePoint &point, uint16 distance) {
		                 insertLocation(point, distance, targets);
	                 });
	return targets.locs;
}

/* ===================================================================== *
   SpecificTileTarget member functions
 * ===================================================================== */

SpecificTileTarget::SpecificTileTarget(Native::SeekableReadStream *stream) {
	debugC(5, kDebugSaveload, "...... SpecificTileTarget");

	//  Restore the tile ID
	_tile = stream->readUint16LE();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

inline int32 SpecificTileTarget::archiveSize() const {
	return sizeof(_tile);
}

void SpecificTileTarget::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Store the tile ID
	out->writeUint16LE(_tile);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of target

int16 SpecificTileTarget::getType() const {
	return kSpecificTileTarget;
}

//----------------------------------------------------------------------
//	Virtual function returning the sizeof this target

size_t SpecificTileTarget::size() const {
	return sizeof(*this);
}

//----------------------------------------------------------------------
//	Create a copy of this target at the specified address

void SpecificTileTarget::clone(void *mem) const {
	new (mem) SpecificTileTarget(*this);
}

//----------------------------------------------------------------------
//	Determine if the specified target is equivalent to this target

bool SpecificTileTarget::operator == (const Target &t) const {
	if (t.getType() != kSpecificTileTarget) return false;

	const SpecificTileTarget *targetPtr = (const SpecificTileTarget *)&t;

	return _tile == targetPtr->_tile;
}

bool SpecificTileTarget::isTarget(StandingTileInfo &sti) const {
	return sti.surfaceRef.tile == _tile;
}

/* ===================================================================== *
   TilePropertyTarget member functions
 * ===================================================================== */

TilePropertyTarget::TilePropertyTarget(Native::SeekableReadStream *stream) {
	debugC(5, kDebugSaveload, "...... TilePropertyTarget");

	//  Restore the TilePropertyID
	_tileProp = stream->readSint16LE();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

inline int32 TilePropertyTarget::archiveSize() const {
	return sizeof(_tileProp);
}

void TilePropertyTarget::write(Native::MemoryWriteStreamDynamic *out) const {
	out->writeSint16LE(_tileProp);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of target

int16 TilePropertyTarget::getType() const {
	return kTilePropertyTarget;
}

//----------------------------------------------------------------------
//	Virtual function returning the sizeof this target

size_t TilePropertyTarget::size() const {
	return sizeof(*this);
}

//----------------------------------------------------------------------
//	Create a copy of this target at the specified address

void TilePropertyTarget::clone(void *mem) const {
	new (mem) TilePropertyTarget(*this);
}

//----------------------------------------------------------------------
//	Determine if the specified target is equivalent to this target

bool TilePropertyTarget::operator == (const Target &t) const {
	if (t.getType() != kTilePropertyTarget) return false;

	const TilePropertyTarget  *targetPtr = (const TilePropertyTarget *)&t;

	return _tileProp == targetPtr->_tileProp;
}

bool TilePropertyTarget::isTarget(StandingTileInfo &sti) const {
	return sti.surfaceTile->hasProperty(*g_vm->_properties->getTileProp(_tileProp));
}

/* ===================================================================== *
   MetaTileTarget member functions
 * ===================================================================== */

template <typename Matches, typename Visit>
static void visitMetaTileTargets(int16 map, const TilePoint &center, TilePoint &point,
                                 Matches matches, Visit visit) {
	TileRegion region;
	region.min.u = (center.u - kMaxMetaDist) >> kTileUVShift;
	region.max.u = (center.u + kMaxMetaDist + kTileUVMask) >> kTileUVShift;
	region.min.v = (center.v - kMaxMetaDist) >> kTileUVShift;
	region.max.v = (center.v + kMaxMetaDist + kTileUVMask) >> kTileUVShift;

	MetaTileIterator iterator(map, region);
	for (MetaTile *tile = iterator.first(&point); tile != nullptr; tile = iterator.next(&point)) {
		if (!matches(tile, point))
			continue;

		point.u <<= kTileUVShift;
		point.v <<= kTileUVShift;
		point.u = clamp(point.u, center.u, point.u + metaTileUVSize - 1);
		point.v = clamp(point.v, center.v, point.v + metaTileUVSize - 1);
		visit(point);
	}
}

TilePoint MetaTileTarget::where(GameWorld *world, const TilePoint &center) const {
	uint16 bestDistance = maxuint16;
	TilePoint best = Nowhere;
	TilePoint candidate;
	visitMetaTileTargets(world->_mapNum, center, candidate,
	                     [&](MetaTile *tile, const TilePoint &point) {
		                     return isTarget(tile, world->_mapNum, point);
	                     },
	                     [&](const TilePoint &point) {
		                     const uint16 distance = (point - center).quickHDistance();
		                     if (distance < bestDistance) {
			                     best = point;
			                     bestDistance = distance;
		                     }
	                     });
	if (best == Nowhere)
		return Nowhere;

	// Preserve the original single-result query's iterator coordinates after a match.
	candidate.z = center.z;
	return candidate;
}

int16 MetaTileTarget::where(GameWorld *world, const TilePoint &center, TargetLocationArray &targets) const {
	TilePoint candidate;
	visitMetaTileTargets(world->_mapNum, center, candidate,
	                     [&](MetaTile *tile, const TilePoint &point) {
		                     return isTarget(tile, world->_mapNum, point);
	                     },
	                     [&](TilePoint &point) {
		                     point.z = center.z;
		                     const uint16 distance = (point - center).quickHDistance();
		                     insertLocation(point, distance, targets);
	                     });
	return targets.locs;
}

/* ===================================================================== *
   SpecificMetaTileTarget member functions
 * ===================================================================== */

SpecificMetaTileTarget::SpecificMetaTileTarget(Native::SeekableReadStream *stream) {
	debugC(5, kDebugSaveload, "...... SpecificMetaTileTarget");

	//  Restore the MetaTileID
	_meta.map = stream->readSint16LE();
	_meta.index = stream->readSint16LE();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

inline int32 SpecificMetaTileTarget::archiveSize() const {
	return sizeof(MetaTileID);
}

void SpecificMetaTileTarget::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Store the MetaTileID
	out->writeSint16LE(_meta.map);
	out->writeSint16LE(_meta.index);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of target

int16 SpecificMetaTileTarget::getType() const {
	return kSpecificMetaTileTarget;
}

//----------------------------------------------------------------------
//	Virtual function returning the sizeof this target

size_t SpecificMetaTileTarget::size() const {
	return sizeof(*this);
}

//----------------------------------------------------------------------
//	Create a copy of this target at the specified address

void SpecificMetaTileTarget::clone(void *mem) const {
	new (mem) SpecificMetaTileTarget(*this);
}

//----------------------------------------------------------------------
//	Determine if the specified target is equivalent to this target

bool SpecificMetaTileTarget::operator == (const Target &t) const {
	if (t.getType() != kSpecificMetaTileTarget) return false;

	const SpecificMetaTileTarget  *targetPtr = (const SpecificMetaTileTarget *)&t;

	return _meta == targetPtr->_meta;
}

bool SpecificMetaTileTarget::isTarget(
    MetaTile *mt,
    int16 mapNum,
    const TilePoint &) const {
	return mt->thisID(mapNum) == _meta;
}

/* ===================================================================== *
   MetaTilePropertyTarget member functions
 * ===================================================================== */

MetaTilePropertyTarget::MetaTilePropertyTarget(Native::SeekableReadStream *stream) {
	debugC(5, kDebugSaveload, "...... MetaTilePropertyTarget");

	//  Restore the MetaTilePropertyID
	_metaProp = stream->readSint16LE();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

inline int32 MetaTilePropertyTarget::archiveSize() const {
	return sizeof(_metaProp);
}

void MetaTilePropertyTarget::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Store the MetaTilePropertyID
	out->writeSint16LE(_metaProp);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of target

int16 MetaTilePropertyTarget::getType() const {
	return kMetaTilePropertyTarget;
}

//----------------------------------------------------------------------
//	Virtual function returning the sizeof this target

size_t MetaTilePropertyTarget::size() const {
	return sizeof(*this);
}

//----------------------------------------------------------------------
//	Create a copy of this target at the specified address

void MetaTilePropertyTarget::clone(void *mem) const {
	new (mem) MetaTilePropertyTarget(*this);
}

//----------------------------------------------------------------------
//	Determine if the specified target is equivalent to this target

bool MetaTilePropertyTarget::operator == (const Target &t) const {
	if (t.getType() != kMetaTilePropertyTarget) return false;

	const MetaTilePropertyTarget  *targetPtr = (const MetaTilePropertyTarget *)&t;

	return _metaProp == targetPtr->_metaProp;
}

bool MetaTilePropertyTarget::isTarget(
    MetaTile *mt,
    int16 mapNum,
    const TilePoint &tp) const {
	return mt->hasProperty(*g_vm->_properties->getMetaTileProp(_metaProp), mapNum, tp);
}

/* ===================================================================== *
   ObjectTarget member functions
 * ===================================================================== */

//  These are recursive functions used to fill a target array
//  by inspecting an object and all of the objects contained in
//  that object
static void insertTargetObject(GameObject *object, int16 distance, TargetObjectArray &array) {
	insertNearestTarget({array.objArray, array.distArray, array.objs, array.size}, object, distance);
}

void ObjectTarget::searchObject(GameObject *objPtr, int16 dist, TargetObjectArray &toa) const {
	//  Determine if this object meets the target criterion
	if (isTarget(objPtr)) {
		insertTargetObject(objPtr, dist, toa);
	}

	//  If this object is containing other objects search the contained
	//  objects
	if (objPtr->IDChild() != Nothing) {
		ContainerIterator   iter(objPtr);
		GameObject *childPtr;

		while (iter.next(&childPtr) != Nothing)
			searchObject(childPtr, dist, toa);
	}
}

void ObjectTarget::searchObject(
    GameObject *objPtr,
    const TilePoint &tp,
    int16 dist,
    TargetLocationArray &tla) const {
	//  Determine if this object meets the target criterion
	if (isTarget(objPtr))
		insertLocation(tp, dist, tla);

	//  If this object is containing other objects search the contained
	//  objects
	if (objPtr->IDChild() != Nothing) {
		ContainerIterator   iter(objPtr);
		GameObject *childPtr;

		while (iter.next(&childPtr) != Nothing)
			searchObject(childPtr, tp, dist, tla);
	}
}

bool ObjectTarget::isObjectTarget() const {
	return true;
}

bool ObjectTarget::matchObjectOrChild(GameObject *&objPtr) const {
	if (isTarget(objPtr))
		return true;
	if (objPtr->IDChild() == Nothing)
		return false;
	RecursiveContainerIterator iter(objPtr);
	for (iter.first(&objPtr); objPtr; iter.next(&objPtr))
		if (isTarget(objPtr))
			return true;
	return false;
}

TilePoint ObjectTarget::where(GameWorld *world, const TilePoint &tp) const {
	int16                   dist,
	                        bestDist = maxint16;
	GameObject     *objPtr = nullptr;
	TilePoint               objCoords,
	                        bestOCoords = Nowhere;
	CircularObjectIterator  iter(world, tp, kMaxObjDist);

	//  Iterate through each object in the vicinity
	for (iter.first(&objPtr, &dist);
	        objPtr != nullptr;
	        iter.next(&objPtr, &dist)) {
		//  Skip this object if we've already found a closer
		//  object
		if (dist <= 0 || dist >= bestDist)
			continue;
		objCoords = objPtr->getLocation();
		if (matchObjectOrChild(objPtr)) {
			bestOCoords = objCoords;
			bestDist = dist;
		}
	}

	return bestOCoords;
}

int16 ObjectTarget::where(
    GameWorld *world,
    const TilePoint &tp,
    TargetLocationArray &tla) const {
	CircularObjectIterator  objIter(world, tp, kMaxObjDist);

	GameObject     *objPtr;
	ObjectID                id;
	int16                   dist;

	//  Iterate through every object in the vicinity and
	//  fill the target array
	for (id = objIter.first(&objPtr, &dist);
	        id != Nothing;
	        id = objIter.next(&objPtr, &dist))
		if (dist > 0)
			searchObject(objPtr, objPtr->getLocation(), dist, tla);

	return tla.locs;
}

GameObject *ObjectTarget::object(
    GameWorld *world,
    const TilePoint &tp) const {
	CircularObjectIterator  objIter(world, tp, kMaxObjDist);

	GameObject     *objPtr,
	               *bestObj = nullptr;
	int16                   dist,
	                        bestDist = maxint16;

	//  Iterate through each object in the vicinity
	for (objIter.first(&objPtr, &dist);
	        objPtr != nullptr;
	        objIter.next(&objPtr, &dist)) {
		//  Skip this object if we have already found a closer object
		if (dist <= 0 || dist >= bestDist)
			continue;
		if (matchObjectOrChild(objPtr)) {
			bestObj = objPtr;
			bestDist = dist;
		}
	}

	return bestObj;
}

int16 ObjectTarget::object(
    GameWorld *world,
    const TilePoint &tp,
    TargetObjectArray &toa) const {
	CircularObjectIterator  objIter(world, tp, kMaxObjDist);

	GameObject     *objPtr;
	ObjectID                id;
	int16                   dist;

	//  Iterate through each object in the vicinity and fill the
	//  array.
	for (id = objIter.first(&objPtr, &dist);
	        id != Nothing;
	        id = objIter.next(&objPtr, &dist))
		if (dist > 0)
			searchObject(objPtr, dist, toa);

	return toa.objs;
}

/* ===================================================================== *
   SpecificObjectTarget member functions
 * ===================================================================== */

SpecificObjectTarget::SpecificObjectTarget(Native::SeekableReadStream *stream) {
	debugC(5, kDebugSaveload, "...... SpecificObjectTarget");

	//  Restore the ObjectID
	_obj = stream->readUint16LE();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

inline int32 SpecificObjectTarget::archiveSize() const {
	return sizeof(_obj);
}

void SpecificObjectTarget::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Store the ObjectID
	out->writeUint16LE(_obj);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of target

int16 SpecificObjectTarget::getType() const {
	return kSpecificObjectTarget;
}

//----------------------------------------------------------------------
//	Virtual function returning the sizeof this target

size_t SpecificObjectTarget::size() const {
	return sizeof(*this);
}

//----------------------------------------------------------------------
//	Create a copy of this target at the specified address

void SpecificObjectTarget::clone(void *mem) const {
	new (mem) SpecificObjectTarget(*this);
}

//----------------------------------------------------------------------
//	Determine if the specified target is equivalent to this target

bool SpecificObjectTarget::operator == (const Target &t) const {
	if (t.getType() != kSpecificObjectTarget) return false;

	const SpecificObjectTarget    *targetPtr = (const SpecificObjectTarget *)&t;

	return _obj == targetPtr->_obj;
}

//----------------------------------------------------------------------
//	Determine if the specified object is the specific object we're looking
//	for

bool SpecificObjectTarget::isTarget(GameObject *testObj) const {
	return testObj->thisID() == _obj;
}

//----------------------------------------------------------------------
//	Return the location of the specific object if it is in the specified
//	world and within the maximum distance of the specified point

TilePoint SpecificObjectTarget::where(
    GameWorld *world,
    const TilePoint &tp) const {
	GameObject *o = GameObject::objectAddress(_obj);

	if (o->world() == world) {
		TilePoint   objLoc = o->getLocation();

		if ((tp - objLoc).quickHDistance() < kMaxObjDist)
			return objLoc;
	}

	return Nowhere;
}

//----------------------------------------------------------------------
//	Return the location of the specific object if it is in the specified
//	world and within the maximum distance of the specified point

int16 SpecificObjectTarget::where(
    GameWorld *world,
    const TilePoint &tp,
    TargetLocationArray &tla) const {
	GameObject *o = GameObject::objectAddress(_obj);

	if (tla.size > 0 && o->world() == world) {
		TilePoint   objLoc = o->getLocation();
		int16       dist = (tp - objLoc).quickHDistance();

		if (dist < kMaxObjDist) {
			tla.locs = 1;
			tla.locArray[0] = objLoc;
			tla.distArray[0] = dist;

			return 1;
		}
	}

	return 0;
}

//----------------------------------------------------------------------
//	Return a pointer to the specific object if it is in the specified
//	world and within the maximum distance of the specified point

GameObject *SpecificObjectTarget::object(
    GameWorld *world,
    const TilePoint &tp) const {
	GameObject *o = GameObject::objectAddress(_obj);

	if (o->world() == world) {
		if ((tp - o->getLocation()).quickHDistance() < kMaxObjDist)
			return o;
	}

	return nullptr;
}

//----------------------------------------------------------------------
//	Return a pointer to the specific object if it is in the specified
//	world and within the maximum distance of the specified point

int16 SpecificObjectTarget::object(
    GameWorld *world,
    const TilePoint &tp,
    TargetObjectArray &toa) const {
	GameObject *o = GameObject::objectAddress(_obj);

	if (toa.size > 0 && o->world() == world) {
		int16       dist = (tp - o->getLocation()).quickHDistance();

		if (dist < kMaxObjDist) {
			toa.objs = 1;
			toa.objArray[0] = o;
			toa.distArray[0] = dist;

			return 1;
		}
	}

	return 0;
}

/* ===================================================================== *
   ObjectPropertyTarget member functions
 * ===================================================================== */

ObjectPropertyTarget::ObjectPropertyTarget(Native::SeekableReadStream *stream) {
	debugC(5, kDebugSaveload, "...... ObjectPropertyTarget");

	//  Restore the ObjectPropertyID
	_objProp = stream->readSint16LE();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

inline int32 ObjectPropertyTarget::archiveSize() const {
	return sizeof(_objProp);
}

void ObjectPropertyTarget::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Store the ObjectPropertyID
	out->writeSint16LE(_objProp);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of target

int16 ObjectPropertyTarget::getType() const {
	return kObjectPropertyTarget;
}

//----------------------------------------------------------------------
//	Virtual function returning the sizeof this target

size_t ObjectPropertyTarget::size() const {
	return sizeof(*this);
}

//----------------------------------------------------------------------
//	Create a copy of this target at the specified address

void ObjectPropertyTarget::clone(void *mem) const {
	new (mem) ObjectPropertyTarget(*this);
}

//----------------------------------------------------------------------
//	Determine if the specified target is equivalent to this target

bool ObjectPropertyTarget::operator == (const Target &t) const {
	if (t.getType() != kObjectPropertyTarget) return false;

	const ObjectPropertyTarget *targetPtr = (const ObjectPropertyTarget *)&t;

	return _objProp == targetPtr->_objProp;
}

bool ObjectPropertyTarget::isTarget(GameObject *testObj) const {
	return testObj->hasProperty(*g_vm->_properties->getObjProp(_objProp));
}

/* ===================================================================== *
   ActorTarget member functions
 * ===================================================================== */

bool ActorTarget::isTarget(GameObject *obj) const {
	return isActor(obj) && isTarget((Actor *)obj);
}

bool ActorTarget::isActorTarget() const {
	return true;
}

Actor *ActorTarget::actor(GameWorld *world, const TilePoint &tp) const {
	return (Actor *)object(world, tp);
}

int16 ActorTarget::actor(
    GameWorld *world,
    const TilePoint &tp,
    TargetActorArray &taa) const {
	int16               result;
	TargetObjectArray   toa(
	    taa.size,
	    (GameObject **)taa.actorArray,
	    taa.distArray);

	result = object(world, tp, toa);
	taa.actors = toa.objs;

	return result;
}

/* ===================================================================== *
   SpecificActorTarget member functions
 * ===================================================================== */

SpecificActorTarget::SpecificActorTarget(Native::SeekableReadStream *stream) {
	debugC(5, kDebugSaveload, "...... SpecificActorTarget");

	ObjectID actorID;

	//  Get the actor's ID
	actorID = stream->readUint16LE();

	//  Convert the actor ID into an Actor pointer
	_a = actorID != Nothing
	    ? (Actor *)GameObject::objectAddress(actorID)
	    :   nullptr;
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

inline int32 SpecificActorTarget::archiveSize() const {
	return sizeof(ObjectID);
}

void SpecificActorTarget::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Convert the actor pointer to an actor ID;
	ObjectID actorID = _a != nullptr ? _a->thisID() : Nothing;

	//  Store the actor ID
	out->writeUint16LE(actorID);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of target

int16 SpecificActorTarget::getType() const {
	return kSpecificActorTarget;
}

//----------------------------------------------------------------------
//	Virtual function returning the sizeof this target

size_t SpecificActorTarget::size() const {
	return sizeof(*this);
}

//----------------------------------------------------------------------
//	Create a copy of this target at the specified address

void SpecificActorTarget::clone(void *mem) const {
	new (mem) SpecificActorTarget(*this);
}

//----------------------------------------------------------------------
//	Determine if the specified target is equivalent to this target

bool SpecificActorTarget::operator == (const Target &t) const {
	if (t.getType() != kSpecificActorTarget) return false;

	const SpecificActorTarget *targetPtr = (const SpecificActorTarget *)&t;

	return _a == targetPtr->_a;
}

//----------------------------------------------------------------------
//	Determine if the specified actor is the specific actor we're looking
//	for

bool SpecificActorTarget::isTarget(Actor *testActor) const {
	return testActor == _a;
}

//----------------------------------------------------------------------
//	Return the location of the specific actor if it is in the specified
//	world and within the maximum distance of the specified point

TilePoint SpecificActorTarget::where(GameWorld *world, const TilePoint &tp) const {
	if (_a->world() == world) {
		TilePoint   actorLoc = _a->getLocation();

		if ((tp - actorLoc).quickHDistance() < kMaxObjDist)
			return actorLoc;
	}

	return Nowhere;
}

//----------------------------------------------------------------------
//	Return the location of the specific actor if it is in the specified
//	world and within the maximum distance of the specified point

int16 SpecificActorTarget::where(GameWorld *world, const TilePoint &tp, TargetLocationArray &tla) const {
	if (tla.size > 0 && _a->world() == world) {
		TilePoint   actorLoc = _a->getLocation();
		int16       dist = (tp - actorLoc).quickHDistance();

		if (dist < kMaxObjDist) {
			tla.locs = 1;
			tla.locArray[0] = actorLoc;
			tla.distArray[0] = dist;

			return 1;
		}
	}

	return 0;
}

//----------------------------------------------------------------------
//	Return an object pointer to the specific actor if it is in the specified
//	world and within the maximum distance of the specified point

GameObject *SpecificActorTarget::object(GameWorld *world, const TilePoint &tp) const {
	if (_a->world() == world) {
		if ((tp - _a->getLocation()).quickHDistance() < kMaxObjDist)
			return _a;
	}

	return nullptr;
}

//----------------------------------------------------------------------
//	Return an object pointer to the specific actor if it is in the specified
//	world and within the maximum distance of the specified point

int16 SpecificActorTarget::object(GameWorld *world, const TilePoint &tp, TargetObjectArray &toa) const {
	if (toa.size > 0 && _a->world() == world) {
		int16       dist = (tp - _a->getLocation()).quickHDistance();

		if (dist < kMaxObjDist) {
			toa.objs = 1;
			toa.objArray[0] = _a;
			toa.distArray[0] = dist;

			return 1;
		}
	}

	return 0;
}

//----------------------------------------------------------------------
//	Return a pointer to the specific actor if it is in the specified
//	world and within the maximum distance of the specified point

Actor *SpecificActorTarget::actor(GameWorld *world, const TilePoint &tp) const {
	if (_a->world() == world) {
		if ((tp - _a->getLocation()).quickHDistance() < kMaxObjDist)
			return _a;
	}

	return nullptr;
}

//----------------------------------------------------------------------
//	Return a pointer to the specific actor if it is in the specified
//	world and within the maximum distance of the specified point

int16 SpecificActorTarget::actor(GameWorld *world, const TilePoint &tp, TargetActorArray &taa) const {
	if (taa.size > 0 && _a->world() == world) {
		int16       dist = (tp - _a->getLocation()).quickHDistance();

		if (dist < kMaxObjDist) {
			taa.actors = 1;
			taa.actorArray[0] = _a;
			taa.distArray[0] = dist;

			return 1;
		}
	}

	return 0;
}

/* ===================================================================== *
   ActorPropertyTarget member functions
 * ===================================================================== */

ActorPropertyTarget::ActorPropertyTarget(Native::SeekableReadStream *stream) {
	debugC(5, kDebugSaveload, "...... ActorPropertyTarget");

	//  Restore the ActorPropertyID
	_actorProp = stream->readSint16LE();
}

//----------------------------------------------------------------------
//	Return the number of bytes needed to archive this object in
//	a buffer

inline int32 ActorPropertyTarget::archiveSize() const {
	return sizeof(_actorProp);
}

void ActorPropertyTarget::write(Native::MemoryWriteStreamDynamic *out) const {
	//  Store the ActorPropertyID
	out->writeSint16LE(_actorProp);
}

//----------------------------------------------------------------------
//	Return an integer representing the type of target

int16 ActorPropertyTarget::getType() const {
	return kActorPropertyTarget;
}

//----------------------------------------------------------------------
//	Virtual function returning the sizeof this target

size_t ActorPropertyTarget::size() const {
	return sizeof(*this);
}

//----------------------------------------------------------------------
//	Create a copy of this target at the specified address

void ActorPropertyTarget::clone(void *mem) const {
	new (mem) ActorPropertyTarget(*this);
}

//----------------------------------------------------------------------
//	Determine if the specified target is equivalent to this target

bool ActorPropertyTarget::operator == (const Target &t) const {
	if (t.getType() != kActorPropertyTarget) return false;

	const ActorPropertyTarget *targetPtr = (const ActorPropertyTarget *)&t;

	return _actorProp == targetPtr->_actorProp;
}

bool ActorPropertyTarget::isTarget(Actor *testActor) const {
	return testActor->hasProperty(*g_vm->_properties->getActorProp(_actorProp));
}

} // end of namespace Saga2
