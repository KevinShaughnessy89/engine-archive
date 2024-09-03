#pragma once

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class CollisionShape;
class PhysicsObject;
enum CollisionType;

class CollisionObject {

    public;
    CollisionObject();
        CollisionObject(CollisionType collisionType);
        void updateCollisionObject(PhysicsObject& obj);
        AABB* getBoundingBox() { return boundingBox; }

        CollisionShape* boundingVolume;
        Sphere* boundingSphere;
        OBB* boundingBox;
        AABB* partitionVolume;
        CollisionType collisionType;

        void initCollisionObject(Model* objectModel);
};