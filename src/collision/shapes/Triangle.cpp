#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/Ray.hpp"
#include "rendering/ShaderProgram.hpp"
#include "collision/shapes/contact/TriangleContactDetails.hpp"
#include "collision/shapes/geometry/TriangleGeometry.hpp"

int Triangle::triangleIndex = 0;

Triangle::Triangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC) {
    vertices[0] = vertexA;
    vertices[1] = vertexB;
    vertices[2] = vertexC;
    TriangleGeometry::calculateNormal(this);
    TriangleGeometry::calculateTriangleMinMax(this);
}

Triangle::Triangle(
    const glm::vec3& vertexA, 
    const glm::vec3& vertexB, 
    const glm::vec3& vertexC,
    int indexA, 
    int indexB, 
    int indexC
) : Triangle(vertexA, vertexB, vertexC) {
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
    glm::vec3 edge1, edge2, h, s, q;
    float a, f, u, v, t;
    CollisionResult* result = new CollisionResult();

    // Check for ray-edge alignment
    for (int i = 0; i < 3; ++i) {
        glm::vec3 edge = this->vertices[(i+1)%3] - vertices[i];
        glm::vec3 cross_product = glm::cross(ray->direction, edge);
        if (glm::length(cross_product) < EPSILON) {
            std::cout << "Ray aligned with edge " << i << std::endl;
            // Handle edge alignment case
            if (TriangleGeometry::checkEdgeIntersection(ray, this->vertices[i], this->vertices[(i+1)%3], EPSILON)) {
                result->collided = true;
                // Calculate intersection point
                // (implementation left as an exercise)
                return result;
            }
        }
    }

    edge1 = this->vertices[1] - this->vertices[0];
    edge2 = this->vertices[2] - this->vertices[0];

    h = glm::cross(ray->direction, edge2);
    a = glm::dot(edge1, h);

    if (std::abs(a) < EPSILON) {
        // Ray is parallel to triangle, check vertices and edges
                std::cout << "Ray is parallel to triangle, checking edges..." << std::endl;
        for (int i = 0; i < 3; ++i) {
            if (TriangleGeometry::checkVertexIntersection(ray, this->vertices[i], EPSILON)) {
                result->collided = true;
                result->intersectionPoint = this->vertices[i];
                return result;
            }
            if (TriangleGeometry::checkEdgeIntersection(ray, this->vertices[i], this->vertices[(i+1)%3], EPSILON)) {
                result->collided = true;
                // Calculate exact intersection point on edge
                // (implementation left as an exercise)
                return result;
            }
        }
                std::cout << "No edge intersection found for parallel ray" << std::endl;
        return result;
    }

    f = 1.0f / a;
    s = ray->origin - this->vertices[0];
    u = f * glm::dot(s, h);

    bool outsideU = (u < 0.0f || u > 1.0f);
    if (outsideU) {
        std::cout << "Intersection failed: u out of bounds (u = " << u << ")" << std::endl;
        return result;
    }

    q = glm::cross(s, edge1);
    v = f * glm::dot(ray->direction, q);

    bool outsideV = (v < 0.0f - EDGE_EPSILON || u + v > 1.0f + EDGE_EPSILON);
    if (outsideV) {
        std::cout << "Intersection failed: v out of bounds (v = " << v << ", u + v = " << u + v << ")" << std::endl;
        return result;
    }

    t = f * glm::dot(edge2, q);

    if (t > EPSILON) {
        result->collided = true;
        result->intersectionPoint = ray->origin + ray->direction * t;
        return result;
    } else {
            std::cout << "Intersection failed: t too small (t = " << t << ")" << std::endl;
    }

    // If we haven't found an intersection yet, check vertices and edges
    if (outsideU && outsideV) {
        for (int i = 0; i < 3; ++i) {
            std::cout << "no intersection yet, testing vertices and edges..." << std::endl;
            if (TriangleGeometry::checkVertexIntersection(ray, this->vertices[i], EPSILON)) {
                result->collided = true;
                result->intersectionPoint = this->vertices[i];
                return result;
            }
            if (TriangleGeometry::checkEdgeIntersection(ray, this->vertices[i], this->vertices[(i+1)%3], EPSILON)) {
                result->collided = true;
                // Calculate exact intersection point on edge
                // (implementation left as an exercise)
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
            result->intersectionPoint =this->vertices[i];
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
    
    // std::cout << "sphereCenter: " << glm::to_string(sphereCenter) << std::endl;
    // std::cout << "sphereRadius: " << sphereRadius << std::endl;

    // std::cout << "triangle " << std::endl;
    // std::cout << "vertex 1:" <<  glm::to_string(vertices[0]) << std::endl;
    // std::cout << "vertex 2:" <<  glm::to_string(vertices[1]) << std::endl;
    // std::cout << "vertex 3:" <<  glm::to_string(vertices[2]) << std::endl;

    // std::cout << "edge1: " << glm::to_string(edge1) << std::endl;
    // std::cout << "edge2: " << glm::to_string(edge2) << std::endl;
    // std::cout << "normal: " << glm::to_string(normal) << std::endl;

    // Find the closest point on the triangle to the sphere center
    glm::vec3 closestPoint = TriangleGeometry::findClosestPointOnTriangle(this, sphere->currentCenter);
    // std::cout << "closestPoint: " << glm::to_string(closestPoint) << std::endl;

    // Calculate the vector from the closest point to the sphere center
    glm::vec3 diff = sphere->currentCenter - closestPoint;
    float distanceSquared = glm::dot(diff, diff);

    // std::cout << "diff: " << glm::to_string(diff) << std::endl;
    // std::cout << "distanceSquared: " << distanceSquared << std::endl;

    // Check for collision
    if (distanceSquared <= sphere->radius * sphere->radius) {
        result->collided = true;
        result->intersectionPoint = closestPoint;

        // std::cout << "Collision detected" << std::endl;
        // std::cout << "intersectionPoint: " << glm::to_string(result->intersectionPoint) << std::endl;

        // Calculate penetration depth
        float distance = std::sqrt(distanceSquared);
        result->penetrationDepth = sphere->radius - distance;

        // std::cout << "distance: " << distance << std::endl;
        // std::cout << "penetrationDepth: " << result->penetrationDepth << std::endl;

        // Calculate normal
        if (distance > 0) {
            result->normal = diff / distance; // Normalize the diff vector
        } else {
            // If the sphere center is exactly on the triangle, use the triangle normal
            result->normal = normal;
        }

        // std::cout << "result->normal: " << glm::to_string(result->normal) << std::endl;

        // Determine if it's a face, edge, or vertex collision
        // if (isPointOnTriangleFace(closestPoint)) {
        //     std::cout << "Intersection with face" << std::endl;
        // } else if (isPointOnTriangleEdge(closestPoint)) {
        //     std::cout << "Intersection with edge" << std::endl;
        // } else {
        //     std::cout << "Intersection with vertex" << std::endl;
        // }
    } else {
        // std::cout << "No collision detected" << std::endl;
    }

    // std::cout << "result->collided: " << (result->collided ? "true" : "false") << std::endl;

    return result;
}

CollisionResult* Triangle::collideWithConvexHull(const ConvexHull* hull) const {
    // Implementation
}

void Triangle::populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
}

void Triangle::populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
}

void Triangle::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
}

void Triangle::populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
}
