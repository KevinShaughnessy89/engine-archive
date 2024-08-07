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
    // This volume is proportional to the area of the triangle formed by projecting the
    // vector s onto the plane of the triangle.
    // The factor f scales this to give a ratio of areas, which is exactly what a barycentric coordinate represents.
    u = f * glm::dot(s, h);

    if (u < 0.0f || u > 1.0f) {
        // std::cout << "found a ray but it's outside this triangle face" << std::endl;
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

CollisionResult* Triangle::sphereTriangleIntersection(const glm::vec3& sphereCenter, float sphereRadius, const Triangle& triangle) {
    
    CollisionResult* result = new CollisionResult();
    
    // Calculate the triangle's normal
    glm::vec3 normal = glm::normalize(glm::cross(triangle.v2 - triangle.v1, triangle.v3 - triangle.v1));
    
    // Calculate the distance from the sphere center to the triangle plane
    float distance = glm::dot(sphereCenter - triangle.v1, normal);
    
    // If the distance is greater than the radius, no collision
    if (std::abs(distance) > sphereRadius) {
        return result;
    }
    
    // Project the sphere center onto the triangle plane
    glm::vec3 pointOnPlane = sphereCenter - normal * distance;
    
    // Check if the projected point is inside the triangle
    glm::vec3 edge0 = triangle.v2 - triangle.v1;
    glm::vec3 edge1 = triangle.v3 - triangle.v2;
    glm::vec3 edge2 = triangle.v1 - triangle.v3;
    glm::vec3 c0 = pointOnPlane - triangle.v1;
    glm::vec3 c1 = pointOnPlane - triangle.v2;
    glm::vec3 c2 = pointOnPlane - triangle.v3;

    if (glm::dot(normal, glm::cross(edge0, c0)) > 0 &&
        glm::dot(normal, glm::cross(edge1, c1)) > 0 &&
        glm::dot(normal, glm::cross(edge2, c2)) > 0) {
        result->collided = true; 
        return result; // Inside the triangle
    }

    // Check if the sphere intersects with the triangle edges or vertices
    float radiusSq = sphereRadius * sphereRadius;
    if (glm::distance2(sphereCenter, triangle.v1) <= radiusSq ||
           glm::distance2(sphereCenter, triangle.v2) <= radiusSq ||
           glm::distance2(sphereCenter, triangle.v3) <= radiusSq ||
           glm::distance2(sphereCenter, glm::closestPointOnLine(sphereCenter, triangle.v1, triangle.v2)) <= radiusSq ||
           glm::distance2(sphereCenter, glm::closestPointOnLine(sphereCenter, triangle.v2, triangle.v3)) <= radiusSq ||
           glm::distance2(sphereCenter, glm::closestPointOnLine(sphereCenter, triangle.v3, triangle.v1)) <= radiusSq) {
        
        result->collided = true;
        return result;
    }
}
