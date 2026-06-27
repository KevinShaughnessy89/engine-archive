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
#include "core/PrecompiledHeader.hpp"
#include "rendering/ShaderProgram.hpp"

void Triangle::defineBoundingVolume(TriangleData& triangle, const GeometricData& geoData) {
    TriangleGeometry::calculateTriangleMinMax(triangle);

    glm::vec3 edge1 = triangle.vertices[1] - triangle.vertices[0];
    glm::vec3 edge2 = triangle.vertices[2] - triangle.vertices[0];
    glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));
}

void Triangle::update(TriangleData& triangleData, const Model* model) {
}

CollisionResult Triangle::collideWithPlane(const ShapeData& triangle, const ShapeData& plane) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& p = std::get<PlaneData>(plane.data);
    // Implementation
    return CollisionResult();
}

CollisionResult Triangle::collideWithAABB(const ShapeData& triangle, const ShapeData& aabb) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& a = std::get<AABBData>(aabb.data);
    // Implementation
    return CollisionResult();
}

CollisionResult Triangle::collideWithTriangle(const ShapeData& triangle, const ShapeData& other) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& o = std::get<TriangleData>(other.data);
    // Implementation
    return CollisionResult();
}

CollisionResult Triangle::intersectRay(const ShapeData& triangle, const ShapeData& ray) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& r = std::get<RayData>(ray.data);

    const float EPSILON = 1e-6f;
    const float BARY_EPS = 1e-4f;

    CollisionResult result;

    glm::vec3 v1 = tri.vertices[0];
    glm::vec3 v2 = tri.vertices[1];
    glm::vec3 v3 = tri.vertices[2];

    glm::vec3 rayDir = glm::normalize(r.direction);
    glm::vec3 edge1 = v2 - v1;
    glm::vec3 edge2 = v3 - v1;

    glm::vec3 s = glm::cross(rayDir, edge2);
    float det = glm::dot(edge1, s);

    if (std::abs(det) < EPSILON) {
        return result;  // Parallel ray or degenerate triangle
    }

    float invDet = 1.0f / det;
    glm::vec3 rayToVertex = r.origin - v1;
    float u = invDet * glm::dot(rayToVertex, s);

    if (u < -BARY_EPS || u > 1.0f + BARY_EPS) {
        return result;
    }

    glm::vec3 q = glm::cross(rayToVertex, edge1);
    float v = invDet * glm::dot(rayDir, q);

    if (v < -BARY_EPS || (u + v) > 1.0f + BARY_EPS) {
        return result;
    }

    float t = invDet * glm::dot(edge2, q);

    if (t > EPSILON) {
        result.collided = true;
        result.contactPoint.position = r.origin + rayDir * t;
        result.t = t;
    }

    return result;
}

CollisionResult Triangle::intersectRayStraightDown(const ShapeData& triangle,
                                                   const ShapeData& ray) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& r = std::get<RayData>(ray.data);

    const float EPSILON = 0.0000001f;

    CollisionResult result;

    // Check if ray origin is very close to any vertex
    for (int i = 0; i < 3; ++i) {
        if (glm::length(r.origin - tri.vertices[i]) < EPSILON) {
            result.collided = true;
            result.contactPoint.position = tri.vertices[i];
            return result;
        }
    }

    return intersectRay(triangle, ray);
}

CollisionResult Triangle::collideWithOBB(const ShapeData& triangle, const ShapeData& obb) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& o = std::get<OBBData>(obb.data);
    // Implementation
    return CollisionResult();
}

CollisionResult Triangle::collideWithSphere(const ShapeData& triangle, const ShapeData& sphere) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& s = std::get<SphereData>(sphere.data);

    CollisionResult result;

    // Compute the closest point on the triangle to the sphere center
    glm::vec3 closestPoint = TriangleGeometry::closestPointOnTriangle(tri, s.currentCenter);

    // Compute the vector from closest point to the sphere center
    glm::vec3 diff = s.currentCenter - closestPoint;
    float distanceSquared = glm::dot(diff, diff);

    // Check for collision
    if (distanceSquared <= s.radius * s.radius) {
        result.collided = true;
        result.contactPoint.position = closestPoint;

        float distance = std::sqrt(distanceSquared);
        result.contactPoint.penetrationDepth = s.radius - distance;

        if (distance > 1e-6f) {
            result.contactPoint.normal = diff / distance;
        } else {
            result.contactPoint.normal = tri.normal;

            glm::vec3 triangleCenter = (tri.vertices[0] + tri.vertices[1] + tri.vertices[2]) / 3.0f;
            glm::vec3 toSphere = s.currentCenter - triangleCenter;

            if (glm::dot(result.contactPoint.normal, toSphere) < 0.0f) {
                result.contactPoint.normal = -result.contactPoint.normal;
            }
        }

        result.t = distance;
    }

    return result;
}

CollisionResult Triangle::collideWithConvexHull(const ShapeData& triangle, const ShapeData& hull) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& h = std::get<ConvexHullData>(hull.data);
    // Implementation
    return CollisionResult();
}

void Triangle::populateContactManifold(const ShapeData& triangle, const ShapeData& plane,
                                       ContactManifold& manifold, const CollisionResult& result,
                                       ContactResolver& contactResolver) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& p = std::get<PlaneData>(plane.data);
    // Implementation
}

void Triangle::populateContactManifoldWithOBB(const ShapeData& triangle, const ShapeData& obb,
                                              ContactManifold& manifold,
                                              const CollisionResult& result,
                                              ContactResolver& contactResolver) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& o = std::get<OBBData>(obb.data);
    // Implementation
}

void Triangle::populateContactManifoldWithAABB(const ShapeData& triangle, const ShapeData& aabb,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& a = std::get<AABBData>(aabb.data);
    // Implementation
}

void Triangle::populateContactManifoldWithPlane(const ShapeData& triangle, const ShapeData& plane,
                                                ContactManifold& manifold,
                                                const CollisionResult& result,
                                                ContactResolver& contactResolver) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& p = std::get<PlaneData>(plane.data);
    // Implementation
}

void Triangle::populateContactManifoldWithConvexHull(const ShapeData& triangle,
                                                     const ShapeData& convexHull,
                                                     ContactManifold& manifold,
                                                     const CollisionResult& result,
                                                     ContactResolver& contactResolver) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& h = std::get<ConvexHullData>(convexHull.data);
    // Implementation
}

void Triangle::populateContactManifoldWithTriangle(const ShapeData& triangle,
                                                   const ShapeData& other,
                                                   ContactManifold& manifold,
                                                   const CollisionResult& result,
                                                   ContactResolver& contactResolver) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& o = std::get<TriangleData>(other.data);
    // Implementation
}

void Triangle::populateContactManifoldWithSphere(const ShapeData& triangle, const ShapeData& sphere,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver) {
    const auto& tri = std::get<TriangleData>(triangle.data);
    const auto& s = std::get<SphereData>(sphere.data);

    // 1. Closest point on triangle to sphere center
    glm::vec3 closest = TriangleGeometry::closestPointOnTriangle(tri, s.currentCenter);

    // 2. Vector from closest point to sphere center
    glm::vec3 v = s.currentCenter - closest;
    float distSq = glm::dot(v, v);
    float radiusSq = s.radius * s.radius;

    if (distSq <= radiusSq) {
        float dist = std::sqrt(distSq);

        glm::vec3 normal;
        if (dist > 1e-6f) {
            normal = v / dist;  // radial
        } else {
            normal = tri.normal;  // fallback
        }

        if (glm::dot(normal, v) < 0.0f) normal = -normal;

        float penetration = s.radius - dist;
        glm::vec3 contactOnSphere = s.currentCenter - normal * s.radius;

        contactResolver.addContactPoint(manifold, contactOnSphere, normal, penetration);
    }
}

// ---- Unchanged ----

std::ostream& operator<<(std::ostream& os, const TriangleData& triangle) {
    return os << "Triangle Vertices: " << glm::to_string(triangle.vertices[0]) << ", "
              << glm::to_string(triangle.vertices[1]) << ", "
              << glm::to_string(triangle.vertices[2]);
}