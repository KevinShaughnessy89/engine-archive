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

CollisionResult* Triangle::collideWith(const CollisionShape* other) const {
    return other->collideWithTriangle(this);
}

CollisionResult* Triangle::collideWithPlane(const Plane* plane) const {
    // Implementation
}

CollisionResult* Triangle::collideWithAABB(const AABB* aabb) const {
    // Implementation
}

CollisionResult* Triangle::collideWithTriangle(const Triangle* triangle) const {
    // Implementation
}

CollisionResult* Triangle::intersectRay(const Ray* ray) const {
    const float EPSILON = 1e-6f;   // For determinant and t threshold
    const float BARY_EPS = 1e-4f;  // For barycentric slack

    CollisionResult* result = new CollisionResult();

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
        result->intersectionPoint = ray->origin + rayDir * t;
        result->t = t;
        // std::cout << "intersection success: t = " << t << "\n";
    } else {
        // std::cout << "intersection failed: t too small or negative (" << t << ")\n";
    }

    return result;
}

CollisionResult* Triangle::intersectRayStraightDown(const Ray* ray) const {
    const float EPSILON = 0.0000001f;
    const float EDGE_EPSILON = 0.01f;
    CollisionResult* result = new CollisionResult();

    // Check if ray origin is very close to any vertex
    for (int i = 0; i < 3; ++i) {
        if (glm::length(ray->origin - this->vertices[i]) < EPSILON) {
            // std::cout << "Ray origin very close to vertex " << i << std::endl;
            result->collided = true;
            result->intersectionPoint = this->vertices[i];
            return result;
        }
    }

    return intersectRay(ray);
}

CollisionResult* Triangle::collideWithOBB(const OBB* obb) const {
    // Implementation
}

CollisionResult* Triangle::collideWithSphere(const Sphere* sphere) const {
    CollisionResult* result = new CollisionResult();

    // Compute the closest point on the triangle to the sphere center
    glm::vec3 closestPoint = TriangleGeometry::closestPointOnTriangle(this, sphere->currentCenter);

    // Compute the vector from closest point to the sphere center
    glm::vec3 diff = sphere->currentCenter - closestPoint;
    float distanceSquared = glm::dot(diff, diff);

    // Check for collision
    if (distanceSquared <= sphere->radius * sphere->radius) {
        result->collided = true;
        result->intersectionPoint = closestPoint;

        float distance = std::sqrt(distanceSquared);
        result->t = distance;
        result->penetrationDepth = sphere->radius - distance;

        if (distance > 0) {
            result->normal = diff / distance;
        } else {
            result->normal = normal;
        }

        if (glm::dot(normal, sphere->currentCenter - closestPoint) < 0.0f)
            result->normal = -result->normal;
    }

    // Debug output block
    bool toggleDebug = false;
    if (toggleDebug && result->collided) {
        std::cout << "=== Sphere-Triangle Collision Debug ===" << std::endl;
        std::cout << "Sphere Center: " << glm::to_string(sphere->currentCenter) << std::endl;
        std::cout << "Sphere Radius: " << sphere->radius << std::endl;
        std::cout << "Triangle:" << std::endl;
        std::cout << "  Vertex 1: " << glm::to_string(vertices[0]) << std::endl;
        std::cout << "  Vertex 2: " << glm::to_string(vertices[1]) << std::endl;
        std::cout << "  Vertex 3: " << glm::to_string(vertices[2]) << std::endl;

        glm::vec3 edge1 = vertices[1] - vertices[0];
        glm::vec3 edge2 = vertices[2] - vertices[0];
        std::cout << "Edge 1: " << glm::to_string(edge1) << std::endl;
        std::cout << "Edge 2: " << glm::to_string(edge2) << std::endl;
        std::cout << "Normal: " << glm::to_string(normal) << std::endl;

        std::cout << "Closest Point: " << glm::to_string(closestPoint) << std::endl;
        std::cout << "Diff Vector: " << glm::to_string(diff) << std::endl;
        std::cout << "Distance Squared: " << distanceSquared << std::endl;

        if (result->collided) {
            std::cout << "Collision Detected!" << std::endl;
            std::cout << "Intersection Point: " << glm::to_string(result->intersectionPoint)
                      << std::endl;
            std::cout << "Penetration Depth: " << result->penetrationDepth << std::endl;
            std::cout << "Collision Normal: " << glm::to_string(result->normal) << std::endl;
        } else {
            std::cout << "No Collision Detected." << std::endl;
        }

        std::cout << "Result->collided: " << (result->collided ? "true" : "false") << std::endl;
        std::cout << "=======================================" << std::endl;
    }

    return result;
}

CollisionResult* Triangle::collideWithConvexHull(const ConvexHull* hull) const {
    // Implementation
}

void Triangle::populateContactManifold(const CollisionShape* other, ContactManifold& manifold,
                                       const CollisionResult* result,
                                       ContactResolver& contactResolver) const {
    other->populateContactManifoldWithTriangle(*this, manifold, result, contactResolver);
}

void Triangle::populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold,
                                               const CollisionResult* result,
                                               ContactResolver& contactResolver) const {
    // Implementation
}

void Triangle::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold,
                                                const CollisionResult* result,
                                                ContactResolver& contactResolver) const {
    // Implementation
}

void Triangle::populateContactManifoldWithSphere(
    const Sphere* sphere, ContactManifold& manifold, const CollisionResult* result,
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
                                                     const CollisionResult* result,
                                                     ContactResolver& contactResolver) const {
    // Implementation
}

std::ostream& operator<<(std::ostream& os, const Triangle& t) {
    return os << "Triangle Vertices: " << glm::to_string(t.vertices[0]) << ", "
              << glm::to_string(t.vertices[1]) << ", " << glm::to_string(t.vertices[2]);
}