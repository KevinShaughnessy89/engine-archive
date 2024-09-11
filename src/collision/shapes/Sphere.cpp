#include "Sphere.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/CollisionAABB.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/Ray.hpp"
#include "rendering/ShaderProgram.hpp"
#include "collision/shapes/contact/SphereContactDetails.hpp"

CollisionResult* Sphere::collideWith(const CollisionShape* other) const {
    return other->collideWithSphere(this);
}

CollisionResult* Sphere::collideWithAABB(const CollisionAABB* aabb) const {
    CollisionResult* result = new CollisionResult();
    
    // find closest point on aabb to sphere
    glm::vec3 closestPoint = glm::clamp(
        this->currentCenter,
        aabb->currentCenter - aabb->halfExtents,
        aabb->currentCenter + aabb->halfExtents
    );

    // Calculate the distance between the sphere center and the closest point on the CollisionAABB
    float distance = glm::distance(this->currentCenter, closestPoint);

    // If the distance is less than or equal to the sphere's radius, they intersect
    if (distance < radius) {
        result->collided = true;
    }

    return result;
}

CollisionResult* Sphere::collideWithTriangle(const Triangle* triangle) const {

    CollisionResult* result = new CollisionResult();

    glm::vec3 closestPoint = triangle->findClosestPointOnTriangle(this->currentCenter);
    float distanceSquared = glm::distance2(closestPoint, this->currentCenter);

    if (distanceSquared <= radius * radius) {
        result->collided = true;
    }

    return result;
}

CollisionResult* Sphere::collideWithOBB(const OBB* obb) const {

    CollisionResult* result = new CollisionResult();

    glm::vec3 closestPoint = obb->currentCorners[0];
    float minDistSq = std::numeric_limits<float>::max();

    // Check vertices
    for (const auto& corner : obb->currentCorners) {
        float distSq = glm::distance2(this->currentCenter, corner);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = corner;
        }
    }

    // Check edges
    for (int i = 0; i < 4; ++i) {
        glm::vec3 edgePoint = closestPointOnLine(this->currentCenter, obb->currentCorners[i], obb->currentCorners[(i+1)%4]);
        float distSq = glm::distance2(this->currentCenter, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }
        
        edgePoint = closestPointOnLine(this->currentCenter, obb->currentCorners[i], obb->currentCorners[i+4]);
        distSq = glm::distance2(this->currentCenter, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }
        

        
        edgePoint = closestPointOnLine(this->currentCenter, obb->currentCorners[i+4], obb->currentCorners[((i+1)%4)+4]);
        distSq = glm::distance2(this->currentCenter, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }
    }

    if (minDistSq <= radius * radius) {
        result->collided = true;
    }

    return result;
}

CollisionResult* Sphere::collideWithConvexHull(const ConvexHull* hull) const {
    
    CollisionResult* result = new CollisionResult();
    
    // Test face normals
    for (const auto& face : hull->currentFaces) {
        glm::vec3 normal = face->normal;
        float sphereProjection = glm::dot(this->currentCenter, normal) + radius;
        float hullMin = std::numeric_limits<float>::max();
        float hullMax = std::numeric_limits<float>::lowest();

        for (const auto& vertex : hull->vertices) {
            float projection = glm::dot(vertex, normal);
            hullMin = std::min(hullMin, projection);
            hullMax = std::max(hullMax, projection);
        }

        if (sphereProjection < hullMin || sphereProjection > hullMax) {
            return result; // Separating axis found
        }
    }

    // Test sphere center to hull vertex axes
    for (const auto& vertex : hull->vertices) {
        glm::vec3 axis = vertex - this->currentCenter;
        float distance = glm::length(axis);
        if (distance > radius) {
            axis /= distance; // Normalize
            float sphereProjection = radius;
            float hullProjection = 0.0f;

            for (const auto& v : hull->vertices) {
                hullProjection = std::max(hullProjection, glm::dot(v - this->currentCenter, axis));
            }

            if (sphereProjection < hullProjection) {
                return result; // Separating axis found
            }
        }
    }
    result->collided = true;
    return result;
}

CollisionResult* Sphere::collideWithSphere(const Sphere* other) const {
    CollisionResult* result = new CollisionResult();

    // Calculate the square of the distance between the centers
    float distanceSquared = glm::distance2(other->currentCenter, this->currentCenter);
    
    // Calculate the square of the sum of the radii
    float radiusSumSquared = (other->radius + radius) * (other->radius + radius);
    
    // If the squared distance is less than or equal to the squared sum of radii, the spheres intersect
    if (distanceSquared <= radiusSumSquared) {
        result->collided = true;
    }

    return result;
}

const ContactDetails& Sphere::Calculator() const { 
    return *calculator;
}  