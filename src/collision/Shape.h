#ifndef _SHAPE
#define _SHAPE

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class Plane;
class AABB;
class PhysicsObject;

struct CollisionResult {
    bool collided;
    glm::vec3 intersectionPoint = glm::vec3(std::numeric_limits<float>::quiet_NaN());
    operator bool() const { return collided; }
};

class Shape {
    public:
        virtual ~Shape() = default;
        virtual void update(PhysicsObject& obj) = 0;
        virtual CollisionResult isColliding(const Shape& other) const = 0;
        virtual CollisionResult isColliding(const Plane& sphere) const = 0;
        virtual CollisionResult isColliding(const AABB& aabb) const = 0;
        enum class Type {
            AABB,
            Plane,
            Projectile
        };
        Type type;
};

 #endif