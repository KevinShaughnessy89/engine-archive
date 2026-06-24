#include "core/PrecompiledHeader.hpp"
#pragma once
#include "collision/CollisionType.hpp"

#include "physics/PhysicsObject.hpp"

class StaticObject : public CollisionObject {
    public:
        StaticObject(CollisionType type, CollisionShape* boundingVolume) : CollisionObject(type, boundingVolume) {}
};