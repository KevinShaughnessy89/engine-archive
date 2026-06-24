#include "core/PrecompiledHeader.hpp"
#include "StaticObject.hpp"
#include "collision/shapes/CollisionShape.hpp"

StaticObject::StaticObject() : CollisionObject() {
    // Set the collision type to STATIC
    this->collisionType = CollisionType::STATIC;

}