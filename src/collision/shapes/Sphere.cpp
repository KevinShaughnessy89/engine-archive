#include "Sphere.h"

CollisionResult* Sphere::collideWith(CollisionShape* other) {
    return other->collideWithSphere(this);
}

CollisionResult* Sphere::collideWithAABB(const AABB* aabb) {
    CollisionResult* result = new CollisionResult();
    
    // find closest point on aabb to sphere
    glm::vec3 closestPoint = glm::clamp(
        center,
        aabb.center - aabb.halfExtents(),
        aabb.center + aabb.halfExtents()
    );

    // Calculate the distance between the sphere center and the closest point on the AABB
    float distance = glm::distance(center, closestPoint);

    // If the distance is less than or equal to the sphere's radius, they intersect
    if (distance < radius) {
        result->collided = true;
    }

    return result;
}

CollisionResult* Sphere::collideWithTriangle(const Triangle* triangle) {

    CollisionResult* result = new CollisionResult();

    glm::vec3 closestPoint = triangle->closestPointOnTriangle(center);
    float distanceSquared = glm::distance2(closestPoint, center);

    if (distanceSquared <= radius * radius) {
        result->collided = true;
    }

    return result;
}

CollisionResult* Sphere::collideWithOBB(const OBB* obb) {
    glm::vec3 closestPoint = obb.currentCorners[0];
    float minDistSq = std::numeric_limits<float>::max();

    // Check vertices
    for (const auto& corner : obb.currentCorners) {
        float distSq = glm::distance2(center, corner);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = corner;
        }
    }

    // Check edges
    for (int i = 0; i < 4; ++i) {
        glm::vec3 edgePoint = closestPointOnLine(center, obb.currentCorners[i], obb.currentCorners[(i+1)%4]);
        float distSq = glm::distance2(center, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }
        
        edgePoint = closestPointOnLine(center, obb.currentCorners[i], obb.currentCorners[i+4]);
        distSq = glm::distance2(center, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }
        
        edgePoint = closestPointOnLine(center, obb.currentCorners[i+4], obb.currentCorners[((i+1)%4)+4]);
        distSq = glm::distance2(center, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }
    }

    return minDistSq <= radius * radius;
}

CollisionResult* Sphere::collideWithConvexHull(const ConvexHull* hull) {
    
    CollisionResult* result = new CollisionResult();
    
    // Test face normals
    for (const auto& face : hull.currentFaces) {
        glm::vec3 normal = face->normal;
        float sphereProjection = glm::dot(center, normal) + radius;
        float hullMin = std::numeric_limits<float>::max();
        float hullMax = std::numeric_limits<float>::lowest();

        for (const auto& vertex : hull.vertices) {
            float projection = glm::dot(vertex, normal);
            hullMin = std::min(hullMin, projection);
            hullMax = std::max(hullMax, projection);
        }

        if (sphereProjection < hullMin || sphereProjection > hullMax) {
            return result; // Separating axis found
        }
    }

    // Test sphere center to hull vertex axes
    for (const auto& vertex : hull.vertices) {
        glm::vec3 axis = vertex - center;
        float distance = glm::length(axis);
        if (distance > radius) {
            axis /= distance; // Normalize
            float sphereProjection = radius;
            float hullProjection = 0.0f;

            for (const auto& v : hull.vertices) {
                hullProjection = std::max(hullProjection, glm::dot(v - center, axis));
            }

            if (sphereProjection < hullProjection) {
                return result; // Separating axis found
            }
        }
    }
    result->collided = true;
    return result;
}

CollisionResult* Sphere::collideWithSphere(const Sphere* other) {

    // Calculate the square of the distance between the centers
    float distanceSquared = glm::distance2(other.center, center);
    
    // Calculate the square of the sum of the radii
    float radiusSumSquared = (other.radius + radius) * (other.radius + radius);
    
    // If the squared distance is less than or equal to the squared sum of radii, the spheres intersect
    return distanceSquared <= radiusSumSquared;
}