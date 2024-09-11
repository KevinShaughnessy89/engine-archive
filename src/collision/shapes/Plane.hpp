#ifndef _PLANE
#define _PLANE

#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/geometry/PlaneGeometry.hpp"

class OBB;
class Ray;
struct ContactManifold;
class ConvexHull;
class ShaderProgram;
class PlaneContactDetails;

class Plane : public CollisionShape, public PlaneGeometry {
    public:
        CollisionResult* collideWith(const CollisionShape* other) const override;
        CollisionResult* collideWithPlane(const Plane* other) const override;
        CollisionResult* collideWithAABB(const CollisionAABB* aabb) const override;
        CollisionResult* collideWithOBB(const OBB* obb) const {}
        CollisionResult* collideWithTriangle(const Triangle* triangle) const override {}
        CollisionResult* collideWithSphere(const Sphere* sphere) const {}
        CollisionResult* intersectRay(const Ray* ray) const override;
        void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* resul, ContactResolver& contactResolvert) const override;
        void populateContactManifoldWithAABB(const CollisionAABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        glm::vec3 getPlanePlaneIntersectionPoint(const Plane* other) const;
        float getPenetrationDepth(const glm::vec3& point, const Plane* other) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override {}
        void render(const ShaderProgram* shader) override;

        PlaneContactDetails* calculator;
        const ContactDetails& Calculator() const override;
};      



#endif