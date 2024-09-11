#pragma once

#include "collision/shapes/geometry/SphereGeometry.hpp"
#include "collision/shapes/CollisionShape.hpp"

class Plane;
class OBB;
class CollisionAABB;
class ConvexHull;
class Triangle;
class Ray;
class ContactManifold;
class SphereContactDetails;

class Sphere : public CollisionShape, public SphereGeometry {

    public:
        CollisionResult* collideWith(const CollisionShape* other) const;
        CollisionResult* collideWithPlane(const Plane* plane) const;
        CollisionResult* collideWithAABB(const CollisionAABB* aabb) const;
        CollisionResult* collideWithOBB(const OBB* obb) const;
        CollisionResult* collideWithTriangle(const Triangle* triangle) const;
        CollisionResult* collideWithSphere(const Sphere* other) const;
        CollisionResult* collideWithConvexHull(const ConvexHull* hull) const;
        CollisionResult* intersectRay(const Ray* ray) const;
        void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const;
        void populateContactManifoldWithAABB(const CollisionAABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const;
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const;
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override {}
        void render(const ShaderProgram* shader);

        SphereContactDetails* calculator;
        const ContactDetails& Calculator() const override; 
};