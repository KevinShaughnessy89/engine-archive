#include "core/PrecompiledHeader.hpp"
#include "Ray.hpp"

#include "collision/CollisionObject.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/OBB.hpp"
#include "physics/PhysicsObject.hpp"

CollisionResultPtr Ray::intersectRay(const CollisionShape* other) const {
    return other->intersectRay(this);
}

CollisionResultPtr Ray::intersectAABB(const glm::vec3& min, const glm::vec3& max) const {
    CollisionResultPtr result = new CollisionResult();

    glm::vec3 invDir = 1.0f / direction;
    glm::vec3 t_min = (min - origin) * invDir;
    glm::vec3 t_max = (max - origin) * invDir;

    glm::vec3 t1 = glm::min(t_min, t_max);
    glm::vec3 t2 = glm::max(t_min, t_max);

    float t_near = glm::max(glm::max(t1.x, t1.y), t1.z);
    float t_far = glm::min(glm::min(t2.x, t2.y), t2.z);

    std::cout << "Ray origin: " << glm::to_string(origin) << std::endl;
    std::cout << "Ray direction: " << glm::to_string(direction) << std::endl;
    std::cout << "AABB min: " << glm::to_string(min) << std::endl;
    std::cout << "AABB max: " << glm::to_string(max) << std::endl;
    std::cout << "t_near: " << t_near << ", t_far: " << t_far << std::endl;

    result->collided = t_near <= t_far && t_far > 0;

    return result;
}

CollisionResultPtr Ray::sweepPath(const PhysicsObject* target, const CollisionShape* other) {
    glm::vec3 move = target->position - target->previousPosition;
    Ray ray(target->previousPosition, glm::normalize(move));
    float distance = glm::length(move);

    CollisionResultPtr result = other->intersectRay(&ray);

    return result;
}

// void Ray::update(PhysicsObject& physicsObject) {
//     return;
// }
