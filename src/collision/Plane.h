#ifndef _PLANE
#define _PLANE

#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

class AABB;
class Ray;
struct ContactManifold;

class Plane : public Shape {
    public:
        glm::vec3 normal;
        float offset;
        glm::vec3 pointOnPlane;
        
        Plane();
        Plane(glm::vec3 pointA, glm::vec3 pointB, glm::vec3 pointC);
        void update(PhysicsObject& ob) override {} // planes don't move right now.
        CollisionResult collideWith(const Shape& other) const override;
        CollisionResult collideWithPlane(const Plane& other) const override;
        CollisionResult collideWithAABB(const AABB& aabb) const override;
        CollisionResult intersectRay(const Ray& ray) const override;
        void populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result) const override;
        void populateContactManifoldWithAABB(const AABB& aabb, ContactManifold& manifold, const CollisionResult& result) const override;
        void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result) const override;
        glm::vec3 getPlanePlaneIntersectionPoint(const Plane& other) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override;
        bool isPointOnPlane(const glm::vec3& point);
        float getPenetrationDepth(const glm::vec3& point, const Plane& other) const;
};



#endif