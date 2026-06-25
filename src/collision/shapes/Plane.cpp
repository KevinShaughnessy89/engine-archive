#include "core/PrecompiledHeader.hpp"
#include "Plane.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Sphere.hpp"
#include "rendering/ShaderProgram.hpp"
#include "collision/shapes/contact/PlaneContactDetails.hpp"


Plane::Plane(glm::vec3 pointA, glm::vec3 pointB, glm::vec3 pointC) {
    normal = glm::normalize(glm::cross( (pointC - pointA), (pointB - pointA)));
    offset = -glm::dot(normal, pointA);
    pointOnPlane = pointA;
}

void Plane::defineBoundingVolume(GeometricData geoData)  {

}

void Plane::update(Model* model) {

}
void Plane::render(const ShaderProgram* shader) {

}

CollisionResultPtr Plane::collideWith(const CollisionShape* other) const {
    return other->collideWithPlane(this);
}

CollisionResultPtr Plane::collideWithPlane(const Plane* plane) const {
    CollisionResultPtr result = new CollisionResult();

    float relativeAngle = glm::dot(this->normal, this->normal);

    if (std::abs(relativeAngle) < 1.0f - Config::EPSILON) {
        result->collided = true;
        result->contactPoint.normal = this->normal;
        result->contactPoint.position = PlaneContactDetails::getPlanePlaneIntersectionPoint(this, plane);
    }

    return result;
}

CollisionResultPtr Plane::collideWithAABB(const AABB* aabb) const {
    
    CollisionResultPtr result = new CollisionResult();

    float rProj = (std::abs(this->normal.x) * aabb->halfExtents.x + std::abs(this->normal.y) * aabb->halfExtents.y
                   + std::abs(this->normal.z) * aabb->halfExtents.z);
    
    float distance = glm::dot(this->normal, aabb->currentCenter) - this->offset;
    
    result->collided = std::abs(distance) <= rProj;;
    
    return result;
}

CollisionResultPtr Plane::collideWithTriangle(const Triangle* triangle) const {
    // Implementation
        return new CollisionResult();

}

CollisionResultPtr Plane::intersectRay(const Ray* ray) const {
    // Implementation
        return new CollisionResult();
}

CollisionResultPtr Plane::collideWithOBB(const OBB* obb) const {
    // Implementation
        return new CollisionResult();

}

CollisionResultPtr Plane::collideWithSphere(const Sphere* sphere) const {
    // Implementation
        return new CollisionResult();

}

CollisionResultPtr Plane::collideWithConvexHull(const ConvexHull* hull) const {
    // Implementation
        return new CollisionResult();

}

void Plane::populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const {
    other->populateContactManifoldWithPlane(this, manifold, result, contactResolver);
}

void Plane::populateContactManifoldWithOBB(const OBB* obb, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const {
    int maxContact = 4;
    for (const auto& vertex : obb->currentCorners) {
        if (maxContact > 0) {
            // Calculate signed distance from vertex to plane
            float distance = glm::dot(this->normal, vertex) - this->offset;
            
            if (glm::epsilonEqual(distance, 0.0f, Config::EPSILON)) {
                // Vertex is very close to the plane
                contactResolver.addContactPoint(manifold, vertex, this->normal, 0.0f, this, obb);
                maxContact--;
            } else if (distance < 0) {
                // Vertex is on the "wrong" side of the plane
                contactResolver.addContactPoint(manifold, vertex, this->normal, -distance, this, obb);
                maxContact--;
            }
        }
    }
}

void Plane::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const {
    contactResolver.addContactPoint(manifold, result->contactPoint.position, result->contactPoint.normal, 
                    PlaneContactDetails::getPenetrationDepth(plane, result->contactPoint.position), this, plane);
}


void Plane::populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const {
    // Implementation
}
