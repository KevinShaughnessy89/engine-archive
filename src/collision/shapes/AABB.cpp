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


void AABB::defineBoundingVolume(Model* objectModel) {
    // this function creates memory leaks
    if (objectModel != NULL) {
        float* max = objectModel->getMaxCoordinates();
        float* min = objectModel->getMinCoordinates();
        
        this->min = glm::vec3(min[0], min[1], min[2]);
        this->max = glm::vec3(max[0], max[1], max[2]);

        // Calculate the range for each axis
        float rangeX = (max[0] - min[0]);
        float rangeY = (max[1] - min[1]);
        float rangeZ = (max[2] - min[2]);


        // Calculate the center using the actual range
        glm::vec3 initialCenter = glm::vec3(
            (max[0] + min[0]) / 2.0f,
            (max[1] + min[1]) / 2.0f,
            (max[2] + min[2]) / 2.0f
        );

        // Calculate half-width extents using the range
        halfExtents = glm::vec3{ 
            rangeX / 2.0f,
            rangeY / 2.0f,
            rangeZ / 2.0f
        };

        this->currentCenter = initialCenter;
        this->initialCenter = initialCenter;

    } else {
        std::cout << "Warning: Object model is NULL. OBB not fully initialized." << std::endl;
    }
}

void AABB::update(PhysicsObject* obj) {
    currentCenter = initialCenter;

    this->currentCenter = glm::vec3(obj->modelMatrix * glm::vec4(this->currentCenter, 1.0f));

    min = glm::vec3(currentCenter.x - halfExtents.x, currentCenter.y - halfExtents.y, currentCenter.z - halfExtents.z);
    max = glm::vec3(currentCenter.x + halfExtents.x, currentCenter.y + halfExtents.y, currentCenter.z + halfExtents.z);
}

void AABB::render(const ShaderProgram* shader) {

}

CollisionResult* AABB::collideWith(const CollisionShape* other) const {
    return other->collideWithAABB(this);
}

CollisionResult* AABB::collideWithPlane(const Plane* plane) const {
    // Implementation
}

CollisionResult* AABB::collideWithAABB(const AABB* other) const {
    
    CollisionResult* result = new CollisionResult();
    
    glm::vec3 distance = glm::abs(this->currentCenter - other->currentCenter);
    glm::vec3 sumHalfExtents = halfExtents + other->halfExtents;
    
    if (glm::all(glm::lessThanEqual(distance, sumHalfExtents))) {
        result->collided = true;
    }
    
return result;
}

CollisionResult* AABB::collideWithTriangle(const Triangle* triangle) const {
    // Implementation
}

CollisionResult* AABB::intersectRay(const Ray* ray) const {
    // Implementation
}

CollisionResult* AABB::collideWithOBB(const OBB* obb) const {
    // Implementation
}

CollisionResult* AABB::collideWithSphere(const Sphere* sphere) const {
    // Implementation
}

CollisionResult* AABB::collideWithConvexHull(const ConvexHull* hull) const {
    // Implementation
}

void AABB::populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
}

void AABB::populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
}

void AABB::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
}

void AABB::populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
}
