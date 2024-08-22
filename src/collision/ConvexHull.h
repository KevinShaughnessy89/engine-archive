#ifndef _CONVEXHULL
#define _CONVEXHULL
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/QuickHull/QuickHull.hpp"

class Plane;

class Triangle;


class ConvexHull : public Shape {
    public:
        ConvexHull(PhysicsObject& obj);
        quickhull::ConvexHull<float> hull;
        std::vector<int> indices;
        std::vector<glm::vec3> vertices;
        std::vector<Triangle*> initialFaces;
        std::vector<Triangle*> currentFaces;
        std::vector<int> cornerIndices;
        std::vector<std::vector<int>> adjacencyList;
        void generateQuickHull(PhysicsObject& obj);
        bool buildMeshComponents();
        void createAdjacencyList();
        void weldVerticesAndUpdateIndices(std::vector<glm::vec3>& vertices, std::vector<int>& indices, float threshold);
        void postProcessing();
        glm::vec3 currentCenter;
        glm::vec3 initialCenter;
        glm::vec3 min;
        glm::vec3 max;
        FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override;
        void calculateCenter(PhysicsObject& obj);
        float calculateSolidAngle(int vertexIndex, const Triangle* triangle);
        bool isCornerVertex(int vertexIndex);
        void update(PhysicsObject* obj) override;
        CollisionResult* collideWith(const Shape* other) const override;;
        CollisionResult* collideWithPlane(const Plane* plane) const override;
        CollisionResult* collideWithAABB(const OBB* obb) const override;
        CollisionResult* intersectRay(const Ray* ray) const override;
        CollisionResult* collideWithTriangle(const Triangle* triangle) const;
        void populateContactManifold(const Shape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void populateContactManifoldWithTraingle(const Triangle* triangle, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const;
        void projectHullOntoAxis(const glm::vec3& axis, float& min, float& max) const;
        bool getPointPenetrationDepth(const glm::vec3& axis, const OBB* obb) const;
        bool faceAABBIntersection(Triangle* face, const OBB* obb, glm::vec3& intersectionPoint) const;
        bool edgeEdgeIntersection(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& p4, glm::vec3& intersectionPoint) const;
        float calculateEdgeEdgePenetrationDepth(const glm::vec3& intersectionPoint,
                                        const glm::vec3& edge1Start, const glm::vec3& edge1End,
                                        const glm::vec3& edge2Start, const glm::vec3& edge2End) const;
        float getPointPenetrationDepth(const OBB* obb, const glm::vec3& point, const glm::vec3& collisionNormal) const;
        float getHullPenetrationDepth(const glm::vec3& axis, const OBB* obb) const;
        glm::vec3 closestPointOnLineSegment(const glm::vec3& point, const glm::vec3& lineStart, const glm::vec3& lineEnd) const;
        float getFacePenetrationDepth(const glm::vec3& point, Triangle* triangle) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3&  point) const override;
        glm::vec3 calculateEdgeEdgeNormal(const glm::vec3& edge1Start, const glm::vec3& edge1End, const glm::vec3& edge2Start, const glm::vec3& edge2End) const;
        void render(const ShaderProgram* shader, AssetType assetType) override;
        std::vector<int> getFurthestVertices(const glm::vec3& positon) const;
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const override {}
        glm::vec3 getVertexAtIndex(const int index) const override {}
        int getVertexCount() const override {return indices.size();}
        glm::vec3 getMin() override { return min; }
        glm::vec3 getMax() override { return max; }
};

#endif