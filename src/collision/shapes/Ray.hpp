#pragma once

#include "core/PrecompiledHeader.hpp"
#include "collision/CollisionAliases.hpp"

class OBB;
class CollisionShape;
struct CollisionResult;
class CollisionObject;
class PhysicsObject;

class Ray {
   public:
    glm::vec3 origin;
    glm::vec3 direction;

    Ray(glm::vec3 x_origin, glm::vec3 x_direction) : origin(x_origin), direction(x_direction) {}
    Ray() : origin(glm::vec3(0.0f, 0.0f, 0.0f)), direction(glm::vec3(0.0f, 0.0f, 0.0f)) {}
    Ray(const Ray* other) : origin(other->origin), direction(other->direction) {}
    CollisionResultPtr intersectAABB(const glm::vec3& min, const glm::vec3& max) const;
    CollisionResultPtr intersectRay(const CollisionShape* other) const;

    static CollisionResultPtr sweepPath(const PhysicsObject* target, const CollisionShape* other);
};