#include "Plane.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/CollisionAABB.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Sphere.hpp"
#include "rendering/ShaderProgram.hpp"
#include "collision/shapes/contact/PlaneContactDetails.hpp"


CollisionResult* Plane::collideWith(const CollisionShape* other) const {
    return other->collideWithPlane(this);
}


CollisionResult* Plane::collideWithAABB(const CollisionAABB* aabb) const {
    float rProj = (std::abs(this->normal.x) * aabb->halfExtents.x + std::abs(this->normal.y) * aabb->halfExtents.y
                   + std::abs(this->normal.z) * aabb->halfExtents.z);
    float distance = glm::dot(this->normal, aabb->currentCenter) - this->offset;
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

void Plane::render(const ShaderProgram* shader) {
    
}

void Plane::populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    other->populateContactManifoldWithPlane(this, manifold, result, contactResolver);
}


void Plane::populateContactManifoldWithAABB(const CollisionAABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    int maxContact = 4;
    for (const auto& vertex : aabb->currentCorners) {
        if (maxContact > 0) {
            // Calculate signed distance from vertex to plane
            float distance = glm::dot(normal, vertex) - offset;
            
            if (glm::epsilonEqual(distance, 0.0f, Config::EPSILON)) {
                // Vertex is very close to the plane
                contactResolver.addContactPoint(manifold, vertex, normal, 0.0f, this, aabb);
                maxContact--;
            } else if (distance < 0) {
                // Vertex is on the "wrong" side of the plane
                contactResolver.addContactPoint(manifold, vertex, normal, -distance, this, aabb);
                maxContact--;
            }
        }
    }
}
void Plane::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    contactResolver.addContactPoint(manifold, result->intersectionPoint, result->normal, 
                    getPenetrationDepth(result->intersectionPoint, plane), this, plane);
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

const ContactDetails& Plane::Calculator() const { 
    return *calculator;
}  