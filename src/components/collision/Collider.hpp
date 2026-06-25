#pragma once
#include "collision/shapes/CollisionShape.hpp"
#include "core/PrecompiledHeader.hpp"

class CollisionShape;

struct Collider {
    std::vector<CollisionShape*> collisionShape;
};