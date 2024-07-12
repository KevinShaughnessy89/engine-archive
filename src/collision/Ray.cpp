#include "Ray.h"
#include "BoundingBox.h"

const float TRAVEL_MAX = 200.0f;

// Plane computePlane(glm::vec3 a, glm::vec3 b, glm::vec3 c) { 
//     Plane p;
//     p.normal = glm::normalize(glm::dot(b-a, c-a));
//     p.point = glm::dot(p.normal, a);
//     return p;
// }

CollisionResult Ray::isColliding(const Shape& other) const {
    return other.isColliding(*this);
}

CollisionResult Ray::isColliding(const Plane& other) const {
    return {false, {}};
}

// tmin: intersection distance, q: point of intersection
CollisionResult Ray::isColliding(const AABB& box) const {
    glm::vec3 intersectionPoint = glm::vec3(0.0f);
    float tmin = 0.0f; // set to -TRAVEL_MAX to get first hit on line
    float tmax = TRAVEL_MAX;

    for (int i = 0; i < 3; i++) {
        // Ray is parallel to slab
        if (std::abs(this->direction[i]) < Config::EPSILON) {  // small value used to handle precision issues in floating-point comparisons.
        // No hit if origin not within slab
            if (this->origin[i] < box.min[i] || this->origin[i] > box.max[i]) return {false, {}};
        }
        float ood = 1.0f / this->direction[i];
        float t1 = (box.min[i] - this->origin[i]) * ood;
        float t2 = (box.max[i] - this->origin[i]) * ood;
        // Make t1 be intersection with near plane, t2 with far plane
        if (t1 > t2) std::swap(t1,t2);

        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        // indicates that the ray's intersection interval with the slabs is empty or invalid.
        if (tmin > tmax) return {false, {}};
    }

    intersectionPoint = this->origin + this->direction * tmin;
    return {true, intersectionPoint};
}

void Ray::update(PhysicsObject& physicsObject) {
    return;
}