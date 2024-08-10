#include "Triangle.h"
#include "ContactResolver.h"
#include "Ray.h"

// Möller–Trumbore algorithm
CollisionResult* Triangle::intersectRay(const Ray& ray) const {
    const float EPSILON = 0.0000001f;
    glm::vec3 edge1, edge2, h, s, q;
    float a, f, u, v, t;
    CollisionResult* result = new CollisionResult();

    edge1 = vertices[1] - vertices[0];
    edge2 = vertices[2] - vertices[0];

    // gives a vector whose magnitude is proportional to the area of
    // the parallelogram formed by rayDirection and edge2.
    h = glm::cross(ray.direction, edge2);

    a = glm::dot(h, edge1);

    if (std::abs(a) < EPSILON) {
        // std::cout << "found a ray but it's parallel to face" << std::endl;
        return result;
    }

    f = 1.0f / std::abs(a);

    s = ray.origin - vertices[0];

    // equivalent to the scalar triple product (s · (rayDirection × edge2)). This triple 
    //product  gives the volume of the parallelepiped formed by these three vectors.
    // This volume is proportional to the area of the formed by projecting the
    // vector s onto the plane of the 
    // The factor f scales this to give a ratio of areas, which is exactly what a barycentric coordinate represents.
    u = f * glm::dot(s, h);

    if (u < 0.0f || u > 1.0f) {
        // std::cout << "found a ray but it's outside this face" << std::endl;
        return result;
    }
    
    q = glm::cross(edge1, s);

    v = f * glm::dot(ray.direction, q);

    if (v < 0.0f || u + v > 1.0f) {
        // std::cout << "found a ray inside u but outside v" << std::endl;
        return result;
    }

    // The dot product of edge2 with q essentially measures how much edge2 aligns with the plane defined by s and edge1
    // this alignment is proportional to the distance along the ray to the intersection point
    t = f * glm::dot(edge2, q);

    if (t > EPSILON) {
        result->collided = true;
        result->intersectionPoint = ray.origin + ray.direction * t;
        // std::cout << "RAY INTERSECTION: " << glm::to_string(result->intersectionPoint) << std::endl;
        return result;
    } else {
        // std::cout << "found a ray but t is too damn small" << std::endl;
        return result;
    }
}

float Triangle::getDistanceAlongNormal(const Ray& ray) const {

    glm::vec3 edge1 = vertices[1] - vertices[0];
    glm::vec3 edge2 = vertices[2] - vertices[0];

    glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));

    float d = -glm::dot(normal, vertices[0]);
    
    float relativeDistance = glm::dot(ray.origin, normal) + d;
    
    return relativeDistance;
}

CollisionResult* Triangle::sphereTriangleIntersection(const glm::vec3& sphereCenter, float sphereRadius) {
    CollisionResult* result = new CollisionResult();
    
    // Calculate the face normal
    glm::vec3 edge1 = vertices[1] - vertices[0];
    glm::vec3 edge2 = vertices[2] - vertices[0];
    glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));
    
    // Find the closest point on the triangle to the sphere center
    glm::vec3 closestPoint = findClosestPointOnTriangle(sphereCenter);
    
    // Calculate the vector from the closest point to the sphere center
    glm::vec3 diff = sphereCenter - closestPoint;
    float distanceSquared = glm::dot(diff, diff);
    
    // Check for collision
    if (distanceSquared <= sphereRadius * sphereRadius) {
        result->collided = true;
        result->intersectionPoint = closestPoint;
        
        // Calculate penetration depth
        float distance = std::sqrt(distanceSquared);
        result->penetrationDepth = sphereRadius - distance;
        
        // Calculate normal
        if (distance > 0) {
            result->normal = diff / distance; // Normalize the diff vector
        } else {
            // If the sphere center is exactly on the triangle, use the triangle normal
            result->normal = normal;
        }
        
        // // Determine if it's a face, edge, or vertex collision
        // if (isPointOnTriangleFace(closestPoint)) {
        //     std::cout << "Intersection with face" << std::endl;
        // } else if (isPointOnTriangleEdge(closestPoint)) {
        //     std::cout << "Intersection with edge" << std::endl;
        // } else {
        //     std::cout << "Intersection with vertex" << std::endl;
        // }
    }
    
    return result;
}

bool Triangle::isPointOnTriangleFace(const glm::vec3& point) {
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

bool Triangle::isPointInTriangle(const glm::vec3& point) {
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

bool Triangle::isPointOnTriangleEdge(const glm::vec3& point) {
    const float EPSILON = 1e-6f; // Adjust as needed
    return (glm::distance2(point, Shape::closestPointOnLine(point, vertices[0], vertices[1])) < EPSILON ||
            glm::distance2(point, Shape::closestPointOnLine(point, vertices[1], vertices[2])) < EPSILON ||
            glm::distance2(point, Shape::closestPointOnLine(point, vertices[2], vertices[0])) < EPSILON);
}

glm::vec3 Triangle::findClosestPointOnTriangle(const glm::vec3& point) {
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