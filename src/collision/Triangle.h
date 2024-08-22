#pragma once

#include "Shape.h"

struct CollisionResult;
class ConvexHull;

class Triangle : public Shape {
    public:
        int index;
        glm::vec3 vertices[3];
        int vertexIndices[3];
        glm::vec3 normal;
        glm::vec3 min;
        glm::vec3 max;
        Triangle* adjacentTriangles[3];
        static int triangleIndex;

        Triangle() = default;
        Triangle(
            const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC,
            int indexA, int indexB, int indexC);
        Triangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC);
        void update(PhysicsObject* obj) override;
        void calculateTriangleMinMax();
        void calculateNormal();
        CollisionResult* collideWith(const Shape* other) const override;
        CollisionResult* collideWithPlane(const Plane* plane) const override {}
        CollisionResult* collideWithAABB(const OBB* obb) const override {}
        CollisionResult* intersectRay(const Ray* ray) const override;
        CollisionResult* intersectRayStraightDown(const Ray* ray) const;
        CollisionResult* collideWithTriangle(const Triangle* triangle) const override {}
        float getDistanceAlongNormal(const Ray* ray) const;
        void populateContactManifold(const Shape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override {}
        FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override {}
        glm::vec3 findClosestPointOnTriangle(const glm::vec3& point) const;
        bool isPointOnTriangleFace(const glm::vec3& point) const;
        bool isPointOnTriangleEdge(const glm::vec3& point) const;
        bool isPointInTriangle(const glm::vec3& point) const;
        bool isPointInTriangleBarycentric(const glm::vec3& barycentric) const;
        bool checkVertexIntersection(const Ray* ray, const glm::vec3& vertex, float epsilon) const;
        bool checkEdgeIntersection(const Ray* ray, const glm::vec3& v1, const glm::vec3& v2, float epsilon) const;
        CollisionResult* collideWithSphere(const glm::vec3& sphereCenter, float sphereRadius) const;
        std::vector<int> getFurthestVertices(const glm::vec3& positon) const override {}
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const override {}
        glm::vec3 getVertexAtIndex(const int index) const override {}
        int getVertexCount() const override {}
        glm::vec3 worldToBarycentric(const glm::vec3& worldPoint) const;
        glm::vec3 barycentricToWorld(const glm::vec3& barycentric) const;
        void render(const ShaderProgram* shader, AssetType assetType) override {}
        glm::vec3 getMin() override { return min; }
        glm::vec3 getMax() override { return max; }
};