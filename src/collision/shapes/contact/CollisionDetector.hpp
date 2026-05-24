#pragma once
#include "core/PrecompiledHeader.hpp"

class CollisionDetector {
    public:
        virtual ~CollisionDetector() = default;
        virtual CollisionResult* collideWith(const CollisionShape* other) const = 0;
        virtual CollisionResult* collideWithPlane(const Plane* plane) const = 0;
        virtual CollisionResult* collideWithAABB(const CollisionAABB* aabb) const = 0;
        virtual CollisionResult* collideWithTriangle(const Triangle* triangle) const = 0;
        virtual CollisionResult* intersectRay(const Ray* ray) const = 0;
        virtual CollisionResult* collideWithOBB(const OBB* obb) const = 0;
        virtual CollisionResult* collideWithSphere(const Sphere* sphere) const = 0;
        virtual CollisionResult* collideWithConvexHull(const ConvexHull* hull) const = 0;
        virtual void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithAABB(const CollisionAABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
  
}
