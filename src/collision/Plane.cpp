#include "Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/AABB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ObjectContact.h"


Plane::Plane() {
    normal = glm::vec3(0.0f);
    offset = 0.0f;
}

Plane::Plane(glm::vec3 pointA, glm::vec3 pointB, glm::vec3 pointC) {
    normal = glm::normalize(glm::cross( (pointC - pointA), (pointB - pointA)));
    offset = -glm::dot(normal, pointA);
    std::cout << "constructed plane with points " << glm::to_string(pointA) << " " << glm::to_string(pointB) << " " << glm::to_string(pointC) << std::endl;
    std::cout << "constructed plane with normal " << glm::to_string(normal) << "and offset " << offset << std::endl;
}

CollisionResult Plane::collideWith(const Shape& other) const {
    return other.collideWithPlane(*this);
}


CollisionResult Plane::collideWithAABB(const AABB& aabb) const {
    float rProj = (std::abs(this->normal.x) * aabb.r[0] + std::abs(this->normal.y) * aabb.r[1]
                   + std::abs(this->normal.z) * aabb.r[2]);
    float distance = glm::dot(this->normal, aabb.currentCenter) - this->offset;
    bool result = std::abs(distance) <= rProj;

    return {result, {}};
}

CollisionResult Plane::collideWithPlane(const Plane& other) const {
    return {false, {}};
}

CollisionResult Plane::intersectRay(const Ray& ray) const {
    return {false, {}};
}

void Plane::populateContactManifold(const Shape& other, ContactManifold& manifold) const {
    other.populateContactManifoldWithPlane(*this, manifold);
}


void Plane::populateContactManifoldWithAABB(const AABB& aabb, ContactManifold& manifold) const {
    aabb.populateContactManifoldWithPlane(*this, manifold);
}
void Plane::populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold) const {
    return;
}

bool Plane::isPointOnPlane(glm::vec3 point) {
    return (glm::dot(normal, point) < offset + Config::EPSILON &&
            glm::dot(normal,point > offset - Config::EPSILON))
}