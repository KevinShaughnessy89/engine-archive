#pragma once

#include "core/PrecompiledHeader.hpp"

class Model;
class CollisionShape;
class PhysicsObject;
class CollisionAABB;
class Sphere;
class OBB;
class CollisionShape;
enum class CollisionType : int;
enum class CollisionLevel : int;

class CollisionObject {

    public:
        CollisionObject();
        CollisionObject(CollisionType collisionType);
        void updateCollisionObject(PhysicsObject& obj);

        CollisionShape* boundingVolume;
        Sphere* boundingSphere;
        OBB* boundingBox;
        CollisionAABB* partitionVolume;
        CollisionType collisionType;

        void initCollisionObject(Model* objectModel);
        CollisionShape* getBV() { return boundingVolume; }
        Sphere* getBoundingSphere() { return boundingSphere; }
        OBB* getBoundingBox() { return boundingBox; }
        CollisionAABB* getPartitionVolume() { return partitionVolume; }
        CollisionType getCollisionType() { return collisionType; }
        CollisionShape* getShape(CollisionLevel level);
};