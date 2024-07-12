#include "Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"

Plane::Plane() {
    normal = glm::vec3(0.0f);
    offset = 0.0f;
}

Plane::Plane(glm::vec3 pointA, glm::vec3 pointB, glm::vec3 pointC) {
    normal = glm::normalize(glm::cross( (pointC - pointA), (pointB - pointA)));
    offset = -glm::dot(normal, pointA);
}

CollisionResult Plane::isColliding(const Shape& other) const {
    return other.isColliding(*this);
}


CollisionResult Plane::isColliding(const AABB& aabb) const {
    float rProj = (std::abs(this->normal.x) * aabb.r[0] + std::abs(this->normal.y) * aabb.r[1]
                   + std::abs(this->normal.z) * aabb.r[2]);
    float distance = glm::dot(this->normal, aabb.center) - this->offset;
    bool result = std::abs(distance) <= rProj;

    return {result, {}};
}

CollisionResult Plane::isColliding(const Plane& other) const {
    return {false, {}};
}