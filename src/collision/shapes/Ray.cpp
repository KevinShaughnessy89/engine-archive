#include "Ray.h"
#include "OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionShape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"

CollisionResult* Ray::intersectRay(const CollisionShape* other) const {
    return other->intersectRay(this);
}

CollisionResult* Ray::intersectAABB(const glm::vec3& min, const glm::vec3& max) const {
    CollisionResult* result = new CollisionResult();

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

// CollisionResult* Ray::collideWithPlane(const Plane* other) const {
//     return {false, {}};
// }


// void Ray::update(PhysicsObject& physicsObject) {
//     return;
// }