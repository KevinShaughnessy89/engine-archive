#ifndef _CONVEXHULL
#define _CONVEXHULL
#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/geometry/ConvexGeometry.hpp"

class Plane;
class ConvexHullContactDetails;
class Triangle;
 

class ConvexHull : public CollisionShape, public ConvexGeometry {
    public:
    
        CollisionResult* collideWith(const CollisionShape* other) const override;;
        CollisionResult* collideWithPlane(const Plane* plane) const override;
        CollisionResult* collideWithAABB(const CollisionAABB* aabb) const override;
        CollisionResult* collideWithOBB(const CollisionAABB* aabb) const {}
        CollisionResult* intersectRay(const Ray* ray) const override;
        CollisionResult* collideWithTriangle(const Triangle* triangle) const;
        CollisionResult* collideWithSphere(const Sphere* sphere) const {}
        void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithAABB(const CollisionAABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithTraingle(const Triangle* triangle, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const;
        bool faceAABBIntersection(Triangle* face, const CollisionAABB* aabb, glm::vec3& intersectionPoint) const;
        bool edgeEdgeIntersection(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& p4, glm::vec3& intersectionPoint) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3&  point) const override;
        void render(const ShaderProgram* shader) override;

        ConvexHullContactDetails* calculator;
        const ContactDetails& Calculator() const override;
};

#endif