#pragma once

#include "CollisionShape.hpp"
#include "collision/shapes/geometry/TriangleGeometry.hpp"

struct CollisionResult;
class ConvexHull;
class Plane;
class Ray;
class OBB;
class ContactManifold;
class ShaderProgram;
class TriangleContactDetails; 

class Triangle : public CollisionShape, public TriangleGeometry {
    public:
        static int triangleIndex;

        Triangle() {}
        Triangle(const glm::vec3 vertexA, const glm::vec3 vertexB, const glm::vec3 vertexC);
        Triangle(
            const glm::vec3 vertexA, const glm::vec3 vertexB, const glm::vec3 vertexC,
            int indexA, int indexB, int indexC
        );
        CollisionResult* collideWith(const CollisionShape* other) const override;
        CollisionResult* collideWithPlane(const Plane* plane) const override {}
        CollisionResult* collideWithAABB(const CollisionAABB* aabb) const override {}
        CollisionResult* collideWithOBB(const OBB* obb) const {}
        CollisionResult* collideWithConvexHull(const ConvexHull* hull) const {}
        CollisionResult* collideWithSphere(const Sphere* sphere) const;
        CollisionResult* intersectRay(const Ray* ray) const override;
        CollisionResult* intersectRayStraightDown(const Ray* ray) const;
        CollisionResult* collideWithTriangle(const Triangle* triangle) const override {}
        void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithAABB(const CollisionAABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        CollisionResult* collideWithSphere(const glm::vec3& sphereCenter, float sphereRadius) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override {}
        void render(const ShaderProgram* shader) override {}

        TriangleContactDetails* calculator;
        const ContactDetails& Calculator() const override; 
};