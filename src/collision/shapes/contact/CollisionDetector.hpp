#pragma once
#include "core/PrecompiledHeader.hpp"
#include "collision/CollisionAliases.hpp"

class CollisionDetector {
    public:
        virtual ~CollisionDetector() = default;
        virtual CollisionResultPtr collideWith(const CollisionShape* other) const = 0;
        virtual CollisionResultPtr collideWithPlane(const PlaneData& plane) const = 0;
        virtual CollisionResultPtr collideWithAABB(const CollisionAABB* aabb) const = 0;
        virtual CollisionResultPtr collideWithTriangle(const Triangle* triangle) const = 0;
        virtual CollisionResultPtr intersectRay(const RayData& ray) const = 0;
        virtual CollisionResultPtr collideWithOBB(const OBBData& obb) const = 0;
        virtual CollisionResultPtr collideWithSphere(const Sphere* sphere) const = 0;
        virtual CollisionResultPtr collideWithConvexHull(const ConvexHullData& hull) const = 0;
        virtual void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithAABB(const CollisionAABB* aabb, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithPlane(const PlaneData& plane, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResultPtr result, ContactResolver& contactResolver) const = 0;
  
}
