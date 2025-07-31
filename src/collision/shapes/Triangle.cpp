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
    TriangleGeometry::calculateTriangleMinMax(this);
}

Triangle::Triangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC,
                   int indexA, int indexB, int indexC)
    : Triangle(vertexA, vertexB, vertexC) {
    this->indices[0] = indexA;
    this->indices[1] = indexB;
    this->indices[2] = indexC;
}

void Triangle::defineBoundingVolume(GeometricData geoData) {
    TriangleGeometry::calculateNormal(this);
    TriangleGeometry::calculateTriangleMinMax(this);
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
    const float EPSILON = 0.0000001f;
    const float EDGE_EPSILON = 0.01f;
    CollisionResult* result = new CollisionResult();

    // Define triangle vertices
    glm::vec3 v1 = this->vertices[0];
    glm::vec3 v2 = this->vertices[1];
    glm::vec3 v3 = this->vertices[2];

    glm::vec3 rayDir = glm::normalize(ray->direction);

    for (int i = 0; i < 3; ++i) {
        glm::vec3 a = (i == 0) ? v1 : (i == 1) ? v2 : v3;
        glm::vec3 b = (i == 0) ? v2 : (i == 1) ? v3 : v1;
        glm::vec3 edge = b - a;

        // CASE - Coplanar to single edge
        glm::vec3 cross_product = glm::cross(rayDir, glm::normalize(edge));
        if (glm::length(cross_product) < EPSILON) {
            // Check if it intersects
            if (TriangleGeometry::checkEdgeIntersection(ray, a, b,
                                                        EPSILON)) {  // If proj(a,b) exists
                glm::vec3 rayToEdge = a - ray->origin;
                float t = glm::dot(rayToEdge, rayDir);  // / glm::dot(rayDir, rayDir); - already = 1
                                                        // since rayDir is normalized
                result->intersectionPoint = ray->origin + rayDir * t;
                result->collided = true;
                return result;
            }
        }
    }

    glm::vec3 edge1 = v2 - v1;
    glm::vec3 edge2 = v3 - v1;

    // scalar triple product, defines volume of parallelepiped, 0 if all 3 points coplanar
    glm::vec3 s = glm::cross(rayDir, edge2);  // Area of parallelepiped
    float det = glm::dot(edge1, s);  // if 0, none of this vector exists outside of the plane
                                     // defined by h // length of parallelepiped

    // CASE - 3 points coplanar
    if (std::abs(det) < EPSILON) {  // 3 points coplanar
        // Ray is parallel to entire triangle
        for (int i = 0; i < 3; ++i) {
            glm::vec3 a = (i == 0) ? v1 : (i == 1) ? v2 : v3;
            glm::vec3 b = (i == 0) ? v2 : (i == 1) ? v3 : v1;

            if (TriangleGeometry::checkVertexIntersection(ray, a, EPSILON)) {
                result->collided = true;
                result->intersectionPoint = a;
                return result;
            }

            if (TriangleGeometry::checkEdgeIntersection(ray, a, b, EPSILON)) {
                result->collided = true;

                // Compute actual intersection point on the edge
                glm::vec3 edge = b - a;
                glm::vec3 toOrigin = ray->origin - a;
                float t = glm::dot(toOrigin, edge) / glm::dot(edge, edge);
                t = glm::clamp(t, 0.0f, 1.0f);
                result->intersectionPoint = a + t * edge;
                return result;
            }
        }

        return result;
    }

    // a measures spatial volume of ray triangle group
    float invDet = 1.0f / det;                 // inverse of scalar triple product, if f is large
    glm::vec3 rayToVertex = ray->origin - v1;  // distance from ray origin to vertex
    float u =
        invDet * glm::dot(rayToVertex, s);  // dot product of triple product area and distance,

    bool outsideU = (u < -EPSILON || u > 1.0f + EPSILON);
    if (outsideU) {
        return result;
    }

    glm::vec3 q = glm::cross(rayToVertex, edge1);
    float v = invDet * glm::dot(rayDir, q);

    bool outsideV = (v < 0.0f - EDGE_EPSILON || u + v > 1.0f + EDGE_EPSILON);
    if (outsideV) {
        return result;
    }

    float t = invDet * glm::dot(edge2, q);

    if (t > -EPSILON) {
        result->collided = true;
        result->intersectionPoint = ray->origin + rayDir * t;
        return result;
    }

    if (outsideU && outsideV) {
        for (int i = 0; i < 3; ++i) {
            glm::vec3 a = (i == 0) ? v1 : (i == 1) ? v2 : v3;
            glm::vec3 b = (i == 0) ? v2 : (i == 1) ? v3 : v1;

            if (TriangleGeometry::checkVertexIntersection(ray, a, EPSILON)) {
                result->collided = true;
                result->intersectionPoint = a;
                return result;
            }

            if (TriangleGeometry::checkEdgeIntersection(ray, a, b, EPSILON)) {
                result->collided = true;
                // Optional: calculate exact intersection on the edge
                return result;
            }
        }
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
    glm::vec3 closestPoint =
        TriangleGeometry::findClosestPointOnTriangle(this, sphere->currentCenter);

    // Compute the vector from closest point to the sphere center
    glm::vec3 diff = sphere->currentCenter - closestPoint;
    float distanceSquared = glm::dot(diff, diff);

    // Check for collision
    if (distanceSquared <= sphere->radius * sphere->radius) {
        result->collided = true;
        result->intersectionPoint = closestPoint;

        float distance = std::sqrt(distanceSquared);
        result->penetrationDepth = sphere->radius - distance;

        if (distance > 0) {
            result->normal = diff / distance;
        } else {
            result->normal = normal;
        }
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
    // Implementation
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

void Triangle::populateContactManifoldWithConvexHull(const ConvexHull& convexHull,
                                                     ContactManifold& manifold,
                                                     const CollisionResult* result,
                                                     ContactResolver& contactResolver) const {
    // Implementation
}
