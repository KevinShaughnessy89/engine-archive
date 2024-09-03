#ifndef _PLANE
#define _PLANE

#include "/home/kevinshaughnessy89/engine/src/collision/CollisionShape.h"

class OBB;
class Ray;
struct ContactManifold;
class ConvexHull;
class ShaderProgram;

class Plane : public CollisionShape, public PlaneGeometry {
    public:
        CollisionResult* collideWith(const CollisionShape* other) const override;
        CollisionResult* collideWithPlane(const Plane* other) const override;
        CollisionResult* collideWithAABB(const OBB* obb) const override;
        CollisionResult* collideWithOBB(const OBB* obb) const {}
        CollisionResult* collideWithTriangle(const Triangle* triangle) const override {}
        CollisionResult* collideWithSphere(const Sphere* sphere) const {}
        CollisionResult* intersectRay(const Ray* ray) const override;
        void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* resul, ContactResolver& contactResolvert) const override;
        void populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        glm::vec3 getPlanePlaneIntersectionPoint(const Plane* other) const;
        float getPenetrationDepth(const glm::vec3& point, const Plane* other) const;
        void render(const ShaderProgram* shader, AssetType assetType) override;
};      



#endif