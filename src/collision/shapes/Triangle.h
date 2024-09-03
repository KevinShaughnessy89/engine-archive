#pragma once

#include "CollisionShape.h"

struct CollisionResult;
class ConvexHull;

class Triangle : public CollisionShape {
    public:
        static int triangleIndex;

        Triangle(const glm::vec3 vertexA, const glm::vec3 vertexB, const glm::vec3 vertexC);
        CollisionResult* collideWith(const CollisionShape* other) const override;
        CollisionResult* collideWithPlane(const Plane* plane) const override {}
        CollisionResult* collideWithAABB(const OBB* obb) const override {}
        CollisionResult* collideWithOBB(const OBB* obb) const {}
        CollisionResult* intersectRay(const Ray* ray) const override;
        CollisionResult* intersectRayStraightDown(const Ray* ray) const;
        CollisionResult* collideWithTriangle(const Triangle* triangle) const override {}
        void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        CollisionResult* collideWithSphere(const glm::vec3& sphereCenter, float sphereRadius) const;
        void render(const ShaderProgram* shader, AssetType assetType) override {}
};