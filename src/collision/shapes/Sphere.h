#pragma once

class Sphere : public CollisionShape, public SphereGeometry {

    public:
         CollisionResult* collideWith(const CollisionShape* other) const;
         CollisionResult* collideWithPlane(const Plane* plane) const;
         CollisionResult* collideWithAABB(const OBB* obb) const;
        CollisionResult* collideWithOBB(const OBB* obb) const;
         CollisionResult* collideWithTriangle(const Triangle* triangle) const;
         CollisionResult* collideWithSphere(const Sphere* other) const
         CollisionResult* collideWithConvexHull(const ConvexHull* hull) const;
         CollisionResult* intersectRay(const Ray* ray) const;
         void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const;
         void populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const;
         void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const;
         void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const;
         void render(const ShaderProgram* shader, AssetType assetType);
}''