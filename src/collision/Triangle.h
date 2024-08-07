#pragma once

#include "Shape.h"

struct CollisionResult;

class Triangle : public Shape {
    public:
        glm::vec3 vertices[3];
        glm::vec3 normal;

        void update(PhysicsObject& obj) override {};
        CollisionResult* collideWith(const Shape& other) const override {}
        CollisionResult* collideWithPlane(const Plane& sphere) const override {}
        CollisionResult* collideWithAABB(const OBB& obb) const override {}
        CollisionResult* intersectRay(const Ray& ray) const override;
        float getDistanceAlongNormal(const Ray& ray) const;
        void populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithAABB(const OBB& obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override {}
        FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override {}
        CollisionResult* sphereTriangleIntersection(const glm::vec3& sphereCenter, float sphereRadius, const Triangle& triangle);
        std::vector<int> getFurthestVertices(const glm::vec3& positon) const override {}
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const override {}
        glm::vec3 getVertexAtIndex(const int index) const override {}
        int getVertexCount() const override {}
        void render(const ShaderProgram* shader, AssetType assetType) override {}
};