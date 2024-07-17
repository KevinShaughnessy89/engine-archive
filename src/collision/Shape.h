#ifndef _SHAPE
#define _SHAPE

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class Plane;
class AABB;
class PhysicsObject;
class Ray;
struct ContactManifold;
struct CollisionResult;

struct CollisionResult {
    bool collided = false;
    glm::vec3 intersectionPoint = glm::vec3(std::numeric_limits<float>::quiet_NaN());
    glm::vec3 normal = glm::vec3(0.0f, 0.0f, 0.0f);
    operator bool() const { return collided; }
};

class Shape {
    public:
        virtual ~Shape() = default;
        virtual void update(PhysicsObject& obj) = 0;
        virtual CollisionResult collideWith(const Shape& other) const = 0;
        virtual CollisionResult collideWithPlane(const Plane& sphere) const = 0;
        virtual CollisionResult collideWithAABB(const AABB& aabb) const = 0;
        virtual CollisionResult intersectRay(const Ray& ray) const = 0;
        virtual void populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result) const = 0;
        virtual void populateContactManifoldWithAABB(const AABB& aabb, ContactManifold& manifold, const CollisionResult& result) const = 0;
        virtual void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result) const = 0;
        virtual glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const = 0;

        enum class Type {
            AABB,
            Plane,
            Projectile
        };
        Type type;
};

 #endif