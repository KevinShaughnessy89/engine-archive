#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Sphere.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/Model.hpp"
#include "physics/PhysicsObject.hpp"

AABB::AABB() {

}

AABB::AABB(glm::vec3 center, glm::vec3 halfExtents) 
    : CollisionShape(center), 
      halfExtents(halfExtents) {}


void AABB::defineBoundingVolume(GeometricData geoData) {
        this->max = geoData.max;
        this->min = geoData.min;

        // Calculate the range for each axis
        float rangeX = (max.x - min.x);
        float rangeY = (max.y - min.y);
        float rangeZ = (max.z - min.z);


        // Calculate the center using the actual range
        glm::vec3 initialCenter = glm::vec3(
            (max.x + min.x) / 2.0f,
            (max.y + min.y) / 2.0f,
            (max.z + min.z) / 2.0f
        );

        // Calculate half-width extents using the range
        halfExtents = glm::vec3{ 
            rangeX / 2.0f,
            rangeY / 2.0f,
            rangeZ / 2.0f
        };

        this->currentCenter = initialCenter;
        this->initialCenter = initialCenter;
}

void AABB::update(Model* model) {
    currentCenter = initialCenter;

    this->currentCenter = glm::vec3(model->modelMatrix * glm::vec4(this->currentCenter, 1.0f));

    min = glm::vec3(currentCenter.x - halfExtents.x, currentCenter.y - halfExtents.y, currentCenter.z - halfExtents.z);
    max = glm::vec3(currentCenter.x + halfExtents.x, currentCenter.y + halfExtents.y, currentCenter.z + halfExtents.z);
}

void AABB::render(const ShaderProgram* shader) {

}

CollisionResultPtr AABB::collideWith(const CollisionShape* other) const {
    return other->collideWithAABB(this);
}

CollisionResultPtr AABB::collideWithPlane(const Plane* plane) const {
    // Implementation
            return new CollisionResult();

}

CollisionResultPtr AABB::collideWithAABB(const AABB* other) const {
    
    CollisionResultPtr result = new CollisionResult();
    
    glm::vec3 distance = glm::abs(this->currentCenter - other->currentCenter);
    glm::vec3 sumHalfExtents = halfExtents + other->halfExtents;
    
    if (glm::all(glm::lessThanEqual(distance, sumHalfExtents))) {
        result->collided = true;
    }
    
return result;
}

CollisionResultPtr AABB::collideWithTriangle(const Triangle* triangle) const {
    // Implementation
        return new CollisionResult();

}

CollisionResultPtr AABB::intersectRay(const Ray* ray) const {
    // Implementation
    return new CollisionResult();
}

CollisionResultPtr AABB::collideWithOBB(const OBB* obb) const {
    // Implementation
        return new CollisionResult();
}

CollisionResultPtr AABB::collideWithSphere(const Sphere* sphere) const {
    // Implementation
            return new CollisionResult();

}

CollisionResultPtr AABB::collideWithConvexHull(const ConvexHull* hull) const {
    // Implementation
        return new CollisionResult();

}

void AABB::populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const {
    // Implementation
}

void AABB::populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const {
    // Implementation
}

void AABB::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const {
    // Implementation
}

void AABB::populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const {
    // Implementation
}
