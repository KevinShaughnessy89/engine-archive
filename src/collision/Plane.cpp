#include "Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ConvexHull.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"


Plane::Plane() {
    normal = glm::vec3(0.0f);
    offset = 0.0f;
    min = glm::vec3(-std::numeric_limits<float>::infinity());
    max = glm::vec3(std::numeric_limits<float>::infinity());
}

Plane::Plane(glm::vec3 pointA, glm::vec3 pointB, glm::vec3 pointC) {
    normal = glm::normalize(glm::cross( (pointC - pointA), (pointB - pointA)));
    offset = -glm::dot(normal, pointA);
    pointOnPlane = pointA;
}

CollisionResult* Plane::collideWith(const Shape* other) const {
    return other->collideWithPlane(this);
}


CollisionResult* Plane::collideWithAABB(const OBB* obb) const {
    float rProj = (std::abs(this->normal.x) * obb->r[0] + std::abs(this->normal.y) * obb->r[1]
                   + std::abs(this->normal.z) * obb->r[2]);
    float distance = glm::dot(this->normal, obb->currentCenter) - this->offset;
    bool collided = std::abs(distance) <= rProj;
    CollisionResult* result = new CollisionResult();
    result->collided = collided;
    return result;
}

CollisionResult* Plane::collideWithPlane(const Plane* other) const {
    CollisionResult* result = new CollisionResult();

    float relativeAngle = glm::dot(this->normal, other->normal);

    if (std::abs(relativeAngle) < 1.0f - Config::EPSILON) {
        result->collided = true;
        result->normal = this->normal;
        result->intersectionPoint = getPlanePlaneIntersectionPoint(other);
    }

    return result;
}

CollisionResult* Plane::intersectRay(const Ray* ray) const {
    return new CollisionResult();
}

void Plane::render(const ShaderProgram* shader, AssetType assetType) {
    
}

void Plane::populateContactManifold(const Shape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    other->populateContactManifoldWithPlane(this, manifold, result, contactResolver);
}


void Plane::populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    int maxContact = 4;
    for (const auto& vertex : obb->currentCorners) {
        if (maxContact > 0) {
            // Calculate signed distance from vertex to plane
            float distance = glm::dot(normal, vertex) - offset;
            
            if (glm::epsilonEqual(distance, 0.0f, Config::EPSILON)) {
                // Vertex is very close to the plane
                contactResolver.addContactPoint(manifold, vertex, normal, 0.0f, this, obb);
                maxContact--;
            } else if (distance < 0) {
                // Vertex is on the "wrong" side of the plane
                contactResolver.addContactPoint(manifold, vertex, normal, -distance, this, obb);
                maxContact--;
            }
        }
    }
}
void Plane::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    contactResolver.addContactPoint(manifold, result->intersectionPoint, result->normal, 
                    getPenetrationDepth(result->intersectionPoint, plane), this, plane);
}

bool Plane::isPointOnPlane(const glm::vec3& point) {
    return (glm::dot(normal, point) < offset + Config::EPSILON &&
            glm::dot(normal,point) > offset - Config::EPSILON);
}

glm::vec3 Plane::getPlanePlaneIntersectionPoint(const Plane* other) const {
    // p = (n1 × n2) × (d2n1 - d1n2) / ||n1 × n2||²
    glm::vec3 crossProduct = glm::cross(this->normal, other->normal);
    return glm::cross(crossProduct, other->offset * this->normal - this->offset * other->normal) 
           / glm::dot(crossProduct, crossProduct);
}

float Plane::getPenetrationDepth(const glm::vec3& point, const Plane* other) const {
    float seperation = glm::dot(other->normal, point) - other->offset;
    return std::abs(std::min(0.0f, seperation));
}

glm::vec3 Plane::calculateIntersectionNormal(const glm::vec3& worldPoint) const {

}

FeatureID Plane::getFeatureID(const glm::vec3& pointCoordinates) const {
    return FeatureID::DEFAULT;
}