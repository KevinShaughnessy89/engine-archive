#ifndef _BOUNDINGBOX
#define _BOUNDINGBOX

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

class PhysicsObject;
class Plane;

class AABB : public Shape {
    public:
        std::vector<glm::vec3> originalCorners;
        std::vector<glm::vec3> corners;
        glm::vec3 center;
        float r[3]; // halfwidth extents rx ry rz
        float min[3];
        float max[3];
        AABB();
        AABB(PhysicsObject& obj);
        void update(PhysicsObject& obj) override;
        CollisionResult isColliding(const Shape& other) const override;
        CollisionResult isColliding(const Plane& plane) const override;
        CollisionResult isColliding(const AABB& other) const override;
};

class OBB : public Shape {
    glm::vec3 c; // center point
    glm::vec3 u[3]; // local x, y, z axes
    glm::vec3 e; // positive half-width extents of OBB along each axis
};

inline std::ostream& operator<<(std::ostream& os, const AABB& aabb) {
    os << std::fixed << std::setprecision(2); // Set float precision to 2 decimal places
    
    os << "AABB {\n"
       << "  center: (" << aabb.center.x << ", " << aabb.center.y << ", " << aabb.center.z << ")\n"
       << "  halfwidth extents (r): [" << aabb.r[0] << ", " << aabb.r[1] << ", " << aabb.r[2] << "]\n"
       << "  min: [" << aabb.min[0] << ", " << aabb.min[1] << ", " << aabb.min[2] << "]\n"
       << "  max: [" << aabb.max[0] << ", " << aabb.max[1] << ", " << aabb.max[2] << "]\n"
       << "}";
    
    return os;
}

#endif