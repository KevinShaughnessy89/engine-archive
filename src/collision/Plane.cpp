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
    pointOnPlane = pointA;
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
    CollisionResult result;

    float relativeAngle = glm::dot(this->normal, other.normal);

    if (std::abs(relativeAngle) < 1.0f - Config::EPSILON) {
        result.collided = true;
        result.normal = this->normal;
        result.intersectionPoint = getPlanePlaneIntersectionPoint(other);
    }
}

CollisionResult Plane::intersectRay(const Ray& ray) const {
    return {false, {}};
}

void Plane::populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result) const {
    other.populateContactManifoldWithPlane(*this, manifold, result);
}


void Plane::populateContactManifoldWithAABB(const AABB& aabb, ContactManifold& manifold, const CollisionResult& result) const {
    int maxContact = 4;
    for (const auto& vertex : aabb.currentCorners) {
        if (maxContact > 0) {
            // Calculate signed distance from vertex to plane
            float distance = glm::dot(normal, vertex) - offset;
            
            if (glm::epsilonEqual(distance, 0.0f, Config::EPSILON)) {
                // Vertex is very close to the plane
                addContactPoint(manifold, vertex, normal, 0.0f);
                maxContact--;
            } else if (distance < 0) {
                // Vertex is on the "wrong" side of the plane
                addContactPoint(manifold, vertex, normal, -distance);
                maxContact--;
            }
        }
    }
}
void Plane::populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result) const {
    addContactPoint(manifold, result.intersectionPoint, result.normal, 
                    getPenetrationDepth(result.intersectionPoint, plane));
}

bool Plane::isPointOnPlane(const glm::vec3& point) {
    return (glm::dot(normal, point) < offset + Config::EPSILON &&
            glm::dot(normal,point) > offset - Config::EPSILON);
}

glm::vec3 Plane::getPlanePlaneIntersectionPoint(const Plane& other) const {
    // p = (n1 × n2) × (d2n1 - d1n2) / ||n1 × n2||²
    glm::vec3 crossProduct = glm::cross(this->normal, other.normal);
    return glm::cross(crossProduct, other.offset * this->normal - this->offset * other.normal) 
           / glm::dot(crossProduct, crossProduct);
}

float Plane::getPenetrationDepth(const glm::vec3& point, const Plane& other) const {
    float seperation = glm::dot(other.normal, point) - other.offset;
    return std::abs(std::min(0.0f, seperation));
}

glm::vec3 Plane::calculateIntersectionNormal(const glm::vec3& worldPoint) const {

}