#pragma once

#include "core/PrecompiledHeader.hpp"

class Model;
class CollisionShape;
class PhysicsObject;
class AABB;
class Sphere;
class OBB;
class ConvexHull;
class CollisionShape;
enum class CollisionType : int;
enum class CollisionLevel : int;

class CollisionObject {

    public:
        CollisionObject();
        CollisionObject(CollisionType collisionType);
        void updateCollisionObject(PhysicsObject* obj);

        CollisionShape* boundingVolume;
        Sphere* boundingSphere;
        OBB* boundingBox;
        AABB* partitionVolume;
        CollisionType collisionType;

        void initCollisionObject(Model* objectModel);
        CollisionShape* getBoundingVolume() { return boundingVolume; }
        Sphere* getBoundingSphere() { return boundingSphere; }
        OBB* getBoundingBox() { return boundingBox; }
        AABB* getPartitionVolume() { return partitionVolume; }
        CollisionType getCollisionType() { return collisionType; }
        CollisionShape* getShape(CollisionLevel level);
};