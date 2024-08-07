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

    a = glm::dot(edge1, h);

    if (a > -EPSILON && a < EPSILON)
        return result;

    f = 1.0f / a;

    s = ray.origin - vertices[0];

    // equivalent to the scalar triple product (s · (rayDirection × edge2)). This triple 
    //product  gives the volume of the parallelepiped formed by these three vectors.
    // This volume is proportional to the area of the triangle formed by projecting the
    // vector s onto the plane of the triangle.
    // The factor f scales this to give a ratio of areas, which is exactly what a barycentric coordinate represents.
    u = f * glm::dot(s, h);

    if (u < 0.0f || u > 1.0f)
        return result;
    

    
    q = glm::cross(s, edge1);

    v = f * glm::dot(ray.direction, q);

    if (v < 0.0f || u + v > 1.0f)
        return result;

    // The dot product of edge2 with q essentially measures how much edge2 aligns with the plane defined by s and edge1
    // this alignment is proportional to the distance along the ray to the intersection point
    t = f * glm::dot(edge2, q);

    if (t > EPSILON) {
        result->collided = true;
        result->intersectionPoint = ray.origin + ray.direction * t;
        return result;
    } else {
        return result;
    }
}