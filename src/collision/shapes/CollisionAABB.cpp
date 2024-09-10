#include "collision/shapes/Triangle.h"
#include "collision/shapes/OBB.h"
#include "collision/shapes/CollisionAABB.h"
#include "collision/shapes/ConvexHull.h"
#include "collision/shapes/Plane.h"
#include "collision/ContactResolver.h"
#include "collision/shapes/Ray.h"
#include "collision/shapes/Sphere.h"
#include "rendering/ShaderProgram.h"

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