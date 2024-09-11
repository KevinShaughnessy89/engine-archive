#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/CollisionAABB.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Sphere.hpp"
#include "rendering/ShaderProgram.hpp"

CollisionResult* CollisionAABB::collideWithAABB(const CollisionAABB* other) const {
    CollisionResult* result = new CollisionResult();
    glm::vec3 distance = glm::abs(currentCenter - other->currentCenter);
    glm::vec3 sumHalfExtents = halfExtents + other->halfExtents;
    if (glm::all(glm::lessThanEqual(distance, sumHalfExtents))) {
        result->collided = true;
    }
    return result;
}

const ContactDetails& CollisionAABB::Calculator() const { 
    return *calculator;
}  