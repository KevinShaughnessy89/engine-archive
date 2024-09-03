#pragma once

class ConvexGeometry : public GeometryObject {

    public:
        std::vector<int> indices;
        std::vector<glm::vec3> vertices;
        std::vector<Triangle*> initialFaces;
        std::vector<Triangle*> currentFaces;
        glm::vec3 currentCenter;
        glm::vec3 initialCenter;
        glm::vec3 min;
        glm::vec3 max;
        ConvexGeometry();
        quickhull::ConvexHull<float> hull;
        std::vector<int> cornerIndices;
        std::vector<std::vector<int>> adjacencyList;
        bool buildMeshComponents();
        void createAdjacencyList();
        void weldVerticesAndUpdateIndices(std::vector<glm::vec3>& vertices, std::vector<int>& indices, float threshold);
        void postProcessing();
        void defineBoundingVolume(Model* objectModel) override;
        void calculateCenter(PhysicsObject& obj);
        float calculateSolidAngle(int vertexIndex, const Triangle* triangle);
        bool isCornerVertex(int vertexIndex);
        void update(PhysicsObject* obj) override;
        void projectHullOntoAxis(const glm::vec3& axis, float& min, float& max) const;
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const override {}
        glm::vec3 calculateEdgeEdgeNormal(const glm::vec3& edge1Start, const glm::vec3& edge1End, const glm::vec3& edge2Start, const glm::vec3& edge2End) const;
}