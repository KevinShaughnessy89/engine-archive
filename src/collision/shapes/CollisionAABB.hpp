#pragma once

#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/geometry/BoxGeometry.hpp"
#include "collision/shapes/contact/AABBContactDetails.hpp"

class Plane;
class Sphere;
class Triangle;
class Ray;
class OBB;
class ConvexHull;
class ContactManifold;
class ShaderProgram;

class CollisionAABB : public CollisionShape, public BoxGeometry {
    public:
        glm::vec3 initialCenter;
        glm::vec3 currentCenter;
        glm::vec3 halfExtents;

        CollisionAABB() = default;
        CollisionAABB(glm::vec3 center, glm::vec3 halfExtents) : BoxGeometry(center, halfExtents) {}
        CollisionResult* collideWithAABB(const CollisionAABB* other) const override;
        CollisionResult* collideWith(const CollisionShape* other) const override {}
        CollisionResult* collideWithPlane(const Plane* plane) const override {}
        CollisionResult* collideWithTriangle(const Triangle* triangle) const override {}
        CollisionResult* intersectRay(const Ray* ray) const override {}
        CollisionResult* collideWithOBB(const OBB* obb) const override {}
        CollisionResult* collideWithSphere(const Sphere* sphere) const override {}
        CollisionResult* collideWithConvexHull(const ConvexHull* hull) const override {}
        void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithAABB(const CollisionAABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override;
        void render(const ShaderProgram* shader) override {};

        AABBContactDetails* calculator;
        const ContactDetails& Calculator() const override;
};