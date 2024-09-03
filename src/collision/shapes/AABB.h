#pragma once

class AABB, public CollisionShape, public BoxGeometry {
    public:
            AABB(glm::vec3 center, glm::vec3 halfExtents) : center(center), halfExtents(halfExtents) {}
            CollisionResult* collideWithAABB(const AABB& other) const override;
            CollisionResult* collideWith(const CollisionShape* other) const override {}
            CollisionResult* collideWithPlane(const Plane* plane) const override {}
            CollisionResult* collideWithTriangle(const Triangle* triangle) const override {}
            CollisionResult* intersectRay(const Ray* ray) const override {}
            CollisionResult* collideWithOBB(const OBB* obb) const override {}
            CollisionResult* collideWithSphere(const Sphere* sphere) const override {}
            CollisionResult* collideWithConvexHull(const ConvexHull* hull) const override {}
            void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
            void populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
            void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
            void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
            void render(const ShaderProgram* shader, AssetType assetType) override {};
};