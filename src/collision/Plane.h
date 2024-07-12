#ifndef _PLANE
#define _PLANE

#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

class AABB;

class Plane : public Shape {
    public:
        glm::vec3 normal;
        float offset;
        
        Plane();
        Plane(glm::vec3 pointA, glm::vec3 pointB, glm::vec3 pointC);
        void update(PhysicsObject& ob) override {} // planes don't move right now.
        CollisionResult isColliding(const Shape& other) const override;
        CollisionResult isColliding(const Plane& other) const override;
        CollisionResult isColliding(const AABB& aabb) const override;
};



#endif