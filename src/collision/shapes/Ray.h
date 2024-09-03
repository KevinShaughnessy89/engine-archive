#ifndef _RAY
#define _RAY
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class OBB;
class CollisionShape;
struct CollisionResult;

class Ray {
    public:
        glm::vec3 origin;
        glm::vec3 direction;

        Ray(glm::vec3 x_origin, glm::vec3 x_direction) : origin(x_origin), direction(x_direction) {}
        Ray() : origin(glm::vec3(0.0f, 0.0f, 0.0f)), direction(glm::vec3(0.0f, 0.0f, 0.0f)) {}
        Ray(const Ray* other) : origin(other->origin), direction(other->direction) {}
        CollisionResult* intersectAABB(const glm::vec3& min, const glm::vec3& max) const;
        CollisionResult* intersectRay(const CollisionShape* other) const;
};

inline std::ostream& operator<<(std::ostream& os, const Ray& ray) {
    os << std::fixed << std::setprecision(3); // Set float precision to 3 decimal places
    
    os << "Ray {\n"
       << "  origin:    (" << ray.origin.x << ", " << ray.origin.y << ", " << ray.origin.z << ")\n"
       << "  direction: (" << ray.direction.x << ", " << ray.direction.y << ", " << ray.direction.z << ")\n"
       << "}";
    
    return os;
}

#endif
