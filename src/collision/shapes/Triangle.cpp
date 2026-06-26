#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/Triangle.hpp"

#include "collision/ContactResolver.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/contact/TriangleContactDetails.hpp"
#include "collision/shapes/geometry/TriangleGeometry.hpp"
#include "rendering/ShaderProgram.hpp"

int Triangle::triangleIndex = 0;

Triangle::Triangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC) {
    vertices[0] = vertexA;
    vertices[1] = vertexB;
    vertices[2] = vertexC;
    TriangleGeometry::calculateNormal(this);
}

Triangle::Triangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC,
                   int indexA, int indexB, int indexC)
    : Triangle(vertexA, vertexB, vertexC) {
    this->indices[0] = indexA;
    this->indices[1] = indexB;
    this->indices[2] = indexC;
}

void Triangle::defineBoundingVolume(GeometricData geoData) {
    TriangleGeometry::calculateTriangleMinMax(this);

    glm::vec3 edge1 = vertices[1] - vertices[0];
    glm::vec3 edge2 = vertices[2] - vertices[0];
    glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));
    planeOffset = glm::dot(normal, vertices[0]);
}

void Triangle::update(Model* model) {
}

void Triangle::render(const ShaderProgram* shader) {
}

CollisionResultPtr Triangle::collideWith(const CollisionShape* other) const {
    return other->collideWithTriangle(this);
}

CollisionResultPtr Triangle::collideWithPlane(const PlaneData& plane) const {
    // Implementation
        return new CollisionResult();

}

CollisionResultPtr Triangle::collideWithAABB(const AABBData& aabb) const {
    // Implementation
        return new CollisionResult();

}

CollisionResultPtr Triangle::collideWithTriangle(const Triangle* triangle) const {
    // Implementation
        return new CollisionResult();

}

CollisionResultPtr Triangle::intersectRay(const RayData& ray) const {
    const float EPSILON = 1e-6f;   // For determinant and t threshold
    const float BARY_EPS = 1e-4f;  // For barycentric slack

    CollisionResultPtr result = new CollisionResult();

    glm::vec3 v1 = this->vertices[0];
    glm::vec3 v2 = this->vertices[1];
    glm::vec3 v3 = this->vertices[2];

    glm::vec3 rayDir = glm::normalize(ray->direction);
    glm::vec3 edge1 = v2 - v1;
    glm::vec3 edge2 = v3 - v1;

    glm::vec3 s = glm::cross(rayDir, edge2);
    float det = glm::dot(edge1, s);

    if (std::abs(det) < EPSILON) {
        // std::cout << "intersection failed: det too small (" << std::abs(det) << ")\n";
        return result;  // Parallel ray or degenerate triangle
    }

    float invDet = 1.0f / det;
    glm::vec3 rayToVertex = ray->origin - v1;
    float u = invDet * glm::dot(rayToVertex, s);

    if (u < -BARY_EPS || u > 1.0f + BARY_EPS) {
        // std::cout << "intersection failed: u out of range (" << u << ")\n";
        return result;
    }

    glm::vec3 q = glm::cross(rayToVertex, edge1);
    float v = invDet * glm::dot(rayDir, q);

    if (v < -BARY_EPS || (u + v) > 1.0f + BARY_EPS) {
        // std::cout << "intersection failed: v or u+v out of range (v=" << v << ", u+v=" << u + v
        //           << ")\n";
        return result;
    }

    float t = invDet * glm::dot(edge2, q);

    if (t > EPSILON) {
        result->collided = true;
        result->contactPoint.position = ray->origin + rayDir * t;
        result->t = t;
        // std::cout << "intersection success: t = " << t << "\n";
    } else {
        // std::cout << "intersection failed: t too small or negative (" << t << ")\n";
    }

    return result;
}

CollisionResultPtr Triangle::intersectRayStraightDown(const RayData& ray) const {
    const float EPSILON = 0.0000001f;
    const float EDGE_EPSILON = 0.01f;
    CollisionResultPtr result = new CollisionResult();

    // Check if ray origin is very close to any vertex
    for (int i = 0; i < 3; ++i) {
        if (glm::length(ray->origin - this->vertices[i]) < EPSILON) {
            // std::cout << "Ray origin very close to vertex " << i << std::endl;
            result->collided = true;
            result->contactPoint.position = this->vertices[i];
            return result;
        }
    }

    return intersectRay(ray);
}

CollisionResultPtr Triangle::collideWithOBB(const OBBData& obb) const {
    // Implementation
        return new CollisionResult();
}

CollisionResultPtr Triangle::collideWithSphere(const Sphere* sphere) const {
    CollisionResultPtr result = new CollisionResult();

    // Compute the closest point on the triangle to the sphere center
    glm::vec3 closestPoint = TriangleGeometry::closestPointOnTriangle(this, sphere->currentCenter);

    // Compute the vector from closest point to the sphere center
    glm::vec3 diff = sphere->currentCenter - closestPoint;
    float distanceSquared = glm::dot(diff, diff);

    // Check for collision
    if (distanceSquared <= sphere->radius * sphere->radius) {
        result->collided = true;
        result->contactPoint.position = closestPoint;

        float distance = std::sqrt(distanceSquared);
        result->contactPoint.penetrationDepth = sphere->radius - distance;

        // CRITICAL FIX: Contact normal should ALWAYS point from surface toward sphere center
        if (distance > 1e-6f) {
            // Normal case: sphere center is not exactly on the surface
            result->contactPoint.normal = diff / distance;  // Points from closest point to sphere center
        } else {
            // Edge case: sphere center is exactly on the triangle surface
            // Use triangle normal, but ensure it points away from the triangle
            result->contactPoint.normal = normal;

            // Double-check: normal should point toward the side where the sphere center is
            // If the sphere is "inside" the surface, we want the normal to push it out
            glm::vec3 triangleCenter = (vertices[0] + vertices[1] + vertices[2]) / 3.0f;
            glm::vec3 toSphere = sphere->currentCenter - triangleCenter;

            if (glm::dot(result->contactPoint.normal, toSphere) < 0.0f) {
                result->contactPoint.normal = -result->contactPoint.normal;
            }
        }

        result->t = distance;
    }

    return result;
}

CollisionResultPtr Triangle::collideWithConvexHull(const ConvexHullData& hull) const {
    // Implementation
    return new CollisionResult();
}

void Triangle::populateContactManifold(const CollisionShape* other, ContactManifold& manifold,
                                       const CollisionResultPtr result,
                                       ContactResolver& contactResolver) const {
    other->populateContactManifoldWithTriangle(*this, manifold, result, contactResolver);
}

void Triangle::populateContactManifoldWithAABB(const AABBData& aabb, ContactManifold& manifold,
                                               const CollisionResultPtr result,
                                               ContactResolver& contactResolver) const {
    // Implementation
}

void Triangle::populateContactManifoldWithPlane(const PlaneData& plane, ContactManifold& manifold,
                                                const CollisionResultPtr result,
                                                ContactResolver& contactResolver) const {
    // Implementation
}

void Triangle::populateContactManifoldWithSphere(
    const Sphere* sphere, ContactManifold& manifold, const CollisionResultPtr result,
    ContactResolver& contactResolver) const {  // 1. Closest point on triangle to sphere center
    glm::vec3 closest = TriangleGeometry::closestPointOnTriangle(this, sphere->currentCenter);

    // 2. Vector from closest point to sphere center
    glm::vec3 v = sphere->currentCenter - closest;
    float distSq = glm::dot(v, v);
    float radiusSq = sphere->radius * sphere->radius;

    if (distSq <= radiusSq) {
        float dist = std::sqrt(distSq);

        // Handle degenerate case: sphere center is exactly on closest point
        glm::vec3 normal;
        if (dist > 1e-6f) {
            normal = v / dist;  // radial
        } else {
            normal = this->normal;  // fallback
        }

        if (glm::dot(normal, v) < 0.0f) normal = -normal;

        float penetration = sphere->radius - dist;
        glm::vec3 contactOnSphere = sphere->currentCenter - normal * sphere->radius;

        contactResolver.addContactPoint(manifold, contactOnSphere, normal, penetration, this,
                                        sphere);
    }
}

void Triangle::populateContactManifoldWithConvexHull(const ConvexHull& convexHull,
                                                     ContactManifold& manifold,
                                                     const CollisionResultPtr result,
                                                     ContactResolver& contactResolver) const {
    // Implementation
}

std::ostream& operator<<(std::ostream& os, const Triangle& t) {
    return os << "Triangle Vertices: " << glm::to_string(t.vertices[0]) << ", "
              << glm::to_string(t.vertices[1]) << ", " << glm::to_string(t.vertices[2]);
}
