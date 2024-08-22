#include "Triangle.h"
#include "ContactResolver.h"
#include "Ray.h"
#include "ConvexHull.h"

int Triangle::triangleIndex = 0;

Triangle::Triangle(
    const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC,
    int indexA, int indexB, int indexC) :
        vertices {vertexA, vertexB, vertexC}, adjacentTriangles {nullptr, nullptr, nullptr},
        vertexIndices {indexA, indexB, indexC} {

    calculateNormal();
    calculateTriangleMinMax();
    index = triangleIndex++;
}

Triangle::Triangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC) :
    vertices {vertexA, vertexB, vertexC} {
    
    calculateNormal();
    calculateTriangleMinMax();
    index = triangleIndex++;
    }

void Triangle::calculateNormal() {
    this->normal = glm::normalize(glm::cross( vertices[1] - vertices[0], vertices[2] - vertices[0]));
}

void Triangle::update(PhysicsObject* obj) {
    
}

void Triangle::calculateTriangleMinMax() {
    glm::vec3 minPoint = vertices[0];
    glm::vec3 maxPoint = vertices[0];

    for (int i = 1; i < 3; ++i) {
        // Update min point
        minPoint.x = std::min(minPoint.x, vertices[i].x);
        minPoint.y = std::min(minPoint.y, vertices[i].y);
        minPoint.z = std::min(minPoint.z, vertices[i].z);
        // Update max point
        maxPoint.x = std::max(maxPoint.x, vertices[i].x);
        maxPoint.y = std::max(maxPoint.y, vertices[i].y);
        maxPoint.z = std::max(maxPoint.z, vertices[i].z);
    }
        // Set triangle min/max
        this->min = minPoint;
        this->max = maxPoint;
}

// Möller–Trumbore algorithm
CollisionResult* Triangle::intersectRay(const Ray* ray) const {
    const float EPSILON = 0.0000001f;
    const float EDGE_EPSILON = 0.01f;
    glm::vec3 edge1, edge2, h, s, q;
    float a, f, u, v, t;
    CollisionResult* result = new CollisionResult();

    // Check for ray-edge alignment
    for (int i = 0; i < 3; ++i) {
        glm::vec3 edge = vertices[(i+1)%3] - vertices[i];
        glm::vec3 cross_product = glm::cross(ray->direction, edge);
        if (glm::length(cross_product) < EPSILON) {
            std::cout << "Ray aligned with edge " << i << std::endl;
            // Handle edge alignment case
            if (checkEdgeIntersection(ray, vertices[i], vertices[(i+1)%3], EPSILON)) {
                result->collided = true;
                // Calculate intersection point
                // (implementation left as an exercise)
                return result;
            }
        }
    }

    edge1 = vertices[1] - vertices[0];
    edge2 = vertices[2] - vertices[0];

    h = glm::cross(ray->direction, edge2);
    a = glm::dot(edge1, h);

    if (std::abs(a) < EPSILON) {
        // Ray is parallel to triangle, check vertices and edges
                std::cout << "Ray is parallel to triangle, checking edges..." << std::endl;
        for (int i = 0; i < 3; ++i) {
            if (checkVertexIntersection(ray, vertices[i], EPSILON)) {
                result->collided = true;
                result->intersectionPoint = vertices[i];
                return result;
            }
            if (checkEdgeIntersection(ray, vertices[i], vertices[(i+1)%3], EPSILON)) {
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
    s = ray->origin - vertices[0];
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
            if (checkVertexIntersection(ray, vertices[i], EPSILON)) {
                result->collided = true;
                result->intersectionPoint = vertices[i];
                return result;
            }
            if (checkEdgeIntersection(ray, vertices[i], vertices[(i+1)%3], EPSILON)) {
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
        if (glm::length(ray->origin - vertices[i]) < EPSILON) {
            // std::cout << "Ray origin very close to vertex " << i << std::endl;
            result->collided = true;
            result->intersectionPoint = vertices[i];
            return result;
        }
    }

    return intersectRay(ray);
}

bool Triangle::checkVertexIntersection(const Ray* ray, const glm::vec3& vertex, float epsilon) const {
    // Calculate the vector from ray origin to vertex
    glm::vec3 v = vertex - ray->origin;
    
    // Project this vector onto the ray direction
    float t = glm::dot(v, ray->direction);
    
    // If t is negative, the vertex is behind the ray origin
    if (t < 0) {
        // std::cout << "checkVertexIntersection: t is negative, the vertex is behind the ray origin" << std::endl;
        return false;
    }
    // Calculate the closest point on the ray to the vertex
    glm::vec3 closestPoint = ray->origin + t * ray->direction;
    
    // Check if this point is close enough to the vertex
    bool distanceCheck = glm::distance(closestPoint, vertex) < epsilon;
    if (distanceCheck) return distanceCheck;
    else {
        // std::cout << "failed at distanceCheck - the closest point on ray is too far from the vertex" << std::endl;
        return distanceCheck;
    }
}

bool Triangle::checkEdgeIntersection(const Ray* ray, const glm::vec3& v1, const glm::vec3& v2, float epsilon) const {
    // Calculate edge vector
    glm::vec3 edge = v2 - v1;
    
    // Calculate vector from ray origin to first vertex
    glm::vec3 w0 = ray->origin - v1;
    
    // Calculate cross products
    glm::vec3 a = glm::cross(ray->direction, edge);
    glm::vec3 b = glm::cross(w0, edge);
    
    // Calculate parameters
    float denom = glm::dot(a, a);
    
    // Check if ray is parallel to edge
    if (denom < epsilon) {
        // std::cout << "checkEdgeIntersection - the ray is parallel to the edge (probably a fucking lie)" << std::endl;
        return false;
    }
    // Calculate and check parameters
    float t = glm::dot(b, a) / denom;
    float u = glm::dot(w0, a) / denom;
    
    // Check if intersection point is on the edge
    if (t >= 0 && u >= 0 && u <= 1) {
        return true;
    } else {
        // std::cout << "checkEdgeIntersection: t >= 0 and u >= 0, and u <= 1 are all false" << std::endl;
        return false;
    }
}

float Triangle::getDistanceAlongNormal(const Ray* ray) const {

    glm::vec3 edge1 = vertices[1] - vertices[0];
    glm::vec3 edge2 = vertices[2] - vertices[0];

    glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));

    float normalDotProduct = glm::dot(normal, ray->direction);
    
    // ensure distance is always measured from the ray origin along the ray direction
    if (normalDotProduct > 0) {
        normal = -normal;
    }

    float d = -glm::dot(normal, vertices[0]);
    
    float relativeDistance = glm::dot(ray->origin, normal) + d;
    
    return relativeDistance;
}

CollisionResult* Triangle::collideWith(const Shape* other) const {
    return other->collideWithTriangle(this);
}

CollisionResult* Triangle::collideWithSphere(const glm::vec3& sphereCenter, float sphereRadius) const {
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
    glm::vec3 closestPoint = findClosestPointOnTriangle(sphereCenter);
    // std::cout << "closestPoint: " << glm::to_string(closestPoint) << std::endl;

    // Calculate the vector from the closest point to the sphere center
    glm::vec3 diff = sphereCenter - closestPoint;
    float distanceSquared = glm::dot(diff, diff);

    // std::cout << "diff: " << glm::to_string(diff) << std::endl;
    // std::cout << "distanceSquared: " << distanceSquared << std::endl;

    // Check for collision
    if (distanceSquared <= sphereRadius * sphereRadius) {
        result->collided = true;
        result->intersectionPoint = closestPoint;

        // std::cout << "Collision detected" << std::endl;
        // std::cout << "intersectionPoint: " << glm::to_string(result->intersectionPoint) << std::endl;

        // Calculate penetration depth
        float distance = std::sqrt(distanceSquared);
        result->penetrationDepth = sphereRadius - distance;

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

bool Triangle::isPointOnTriangleFace(const glm::vec3& point) const {
    glm::vec3 edge0 = vertices[1] - vertices[0];
    glm::vec3 edge1 = vertices[2] - vertices[1];
    glm::vec3 edge2 = vertices[0] - vertices[2];
    glm::vec3 c0 = point - vertices[0];
    glm::vec3 c1 = point - vertices[1];
    glm::vec3 c2 = point - vertices[2];
    glm::vec3 normal = glm::normalize(glm::cross(edge0, -edge2));
    return (glm::dot(normal, glm::cross(edge0, c0)) > 0 &&
            glm::dot(normal, glm::cross(edge1, c1)) > 0 &&
            glm::dot(normal, glm::cross(edge2, c2)) > 0);
}

bool Triangle::isPointInTriangle(const glm::vec3& point) const {
    glm::vec3 v0 = vertices[1] - vertices[0];
    glm::vec3 v1 = vertices[2] - vertices[0];
    glm::vec3 v2 = point - vertices[0];

    float d00 = glm::dot(v0, v0);
    float d01 = glm::dot(v0, v1);
    float d11 = glm::dot(v1, v1);
    float d20 = glm::dot(v2, v0);
    float d21 = glm::dot(v2, v1);

    float denom = d00 * d11 - d01 * d01;
    float v = (d11 * d20 - d01 * d21) / denom;
    float w = (d00 * d21 - d01 * d20) / denom;
    float u = 1.0f - v - w;

    return u >= 0.0f && v >= 0.0f && w >= 0.0f && (u + v + w <= 1.0f);
}

bool Triangle::isPointInTriangleBarycentric(const glm::vec3& barycentric) const {
    return barycentric.x >= 0 && barycentric.y >= 0 && barycentric.z >= 0 &&
            std::abs(barycentric.x + barycentric.y + barycentric.z - 1.0f) < 1e-6f;
}

bool Triangle::isPointOnTriangleEdge(const glm::vec3& point) const {
    const float EPSILON = 1e-6f; // Adjust as needed
    return (glm::distance2(point, Shape::closestPointOnLine(point, vertices[0], vertices[1])) < EPSILON ||
            glm::distance2(point, Shape::closestPointOnLine(point, vertices[1], vertices[2])) < EPSILON ||
            glm::distance2(point, Shape::closestPointOnLine(point, vertices[2], vertices[0])) < EPSILON);
}

glm::vec3 Triangle::findClosestPointOnTriangle(const glm::vec3& point) const {
    glm::vec3 ab = vertices[1] - vertices[0];
    glm::vec3 ac = vertices[2] - vertices[0];
    glm::vec3 ap = point - vertices[0];

    float d1 = glm::dot(ab, ap);
    float d2 = glm::dot(ac, ap);

    // Check if P in vertex region outside A
    if (d1 <= 0.0f && d2 <= 0.0f) {
        return vertices[0];
    }

    // Check if P in vertex region outside B
    glm::vec3 bp = point - vertices[1];
    float d3 = glm::dot(ab, bp);
    float d4 = glm::dot(ac, bp);
    if (d3 >= 0.0f && d4 <= d3) {
        return vertices[1];
    }

    // Check if P in edge region of AB, if so return projection of P onto AB
    float vc = d1*d4 - d3*d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
        float v = d1 / (d1 - d3);
        return vertices[0] + v * ab;
    }

    // Check if P in vertex region outside C
    glm::vec3 cp = point - vertices[2];
    float d5 = glm::dot(ab, cp);
    float d6 = glm::dot(ac, cp);
    if (d6 >= 0.0f && d5 <= d6) {
        return vertices[2];
    }

    // Check if P in edge region of AC, if so return projection of P onto AC
    float vb = d5*d2 - d1*d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
        float w = d2 / (d2 - d6);
        return vertices[0] + w * ac;
    }

    // Check if P in edge region of BC, if so return projection of P onto BC
    float va = d3*d6 - d5*d4;
    glm::vec3 bc = vertices[2] - vertices[1];
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
        float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        return vertices[1] + w * bc;
    }

    // P inside face region. Compute Q through its barycentric coordinates
    float denom = 1.0f / (va + vb + vc);
    float v = vb * denom;
    float w = vc * denom;
    return vertices[0] + ab * v + ac * w;
}

glm::vec3 Triangle::worldToBarycentric(const glm::vec3& worldPoint) const {
    glm::vec3 v0 = this->vertices[1] - this->vertices[0];
    glm::vec3 v1 = this->vertices[2] - this->vertices[0];
    glm::vec3 v2 = worldPoint - this->vertices[0];

    float d00 = glm::dot(v0, v0);
    float d01 = glm::dot(v0, v1);
    float d11 = glm::dot(v1, v1);
    float d20 = glm::dot(v2, v0);
    float d21 = glm::dot(v2, v1);

    float denom = d00 * d11 - d01 * d01;
    float v = (d11 * d20 - d01 * d21) / denom;
    float w = (d00 * d21 - d01 * d20) / denom;
    float u = 1.0f - v - w;

    return glm::vec3(u, v, w);
}

glm::vec3 Triangle::barycentricToWorld(const glm::vec3& barycentric) const{
    return this->vertices[0] * barycentric.x +
            this->vertices[1] * barycentric.y +
            this->vertices[2] * barycentric.z;
}

void Triangle::populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {

    // glm::vec3 position;
    // glm::vec3 normal;
    // float penetrationDepth;
    // float frictionCoefficient;
    // FeatureID idBodyA;
    // FeatureID idBodyB;


}