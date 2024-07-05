#ifndef _RAY
#define _RAY
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

struct AABB;

struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;

    Ray(glm::vec3 x_origin, glm::vec3 x_direction) : origin(x_origin), direction(x_direction) {}
    Ray() : origin(glm::vec3(0.0f, 0.0f, 0.0f)), direction(glm::vec3(0.0f, 0.0f, 0.0f)) {}
    Ray(const Ray& other) : origin(other.origin), direction(other.direction) {}
};

// Equation of plane n (dot) X = d where X is a point on the plane, d is distance of plane from 
// origin, and n is the unit normal
// struct Plane {
//     glm::vec3 normal;
//     glm::vec3 point; // coordinate on plane
// };

bool intersectRayAABB(Ray ray, AABB box, float& tmin, glm::vec3& q);
// Plane computePlane(glm::vec3 a, glm::vec3 b, glm::vec3 c);

inline std::ostream& operator<<(std::ostream& os, const Ray& ray) {
    os << std::fixed << std::setprecision(3); // Set float precision to 3 decimal places
    
    os << "Ray {\n"
       << "  origin:    (" << ray.origin.x << ", " << ray.origin.y << ", " << ray.origin.z << ")\n"
       << "  direction: (" << ray.direction.x << ", " << ray.direction.y << ", " << ray.direction.z << ")\n"
       << "}";
    
    return os;
}

#endif
