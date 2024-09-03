#pragma once

class TriangleGeometry : public GeometryObject {
    public:
        glm::vec3 vertices[3];
        glm::vec3 normal;
        glm::vec3 min;
        glm::vec3 max;
        TriangleGeometry(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC);
        void defineBoundingVolume(Model* objectModel) override {}
        void update(PhysicsObject* obj) override;
        void calculateTriangleMinMax();
        void calculateNormal();
        float getDistanceAlongNormal(const Ray* ray) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override {}
        FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override {}
        glm::vec3 findClosestPointOnTriangle(const glm::vec3& point) const;
        bool isPointOnTriangleFace(const glm::vec3& point) const;
        bool isPointOnTriangleEdge(const glm::vec3& point) const;
        bool isPointInTriangle(const glm::vec3& point) const;
        bool isPointInTriangleBarycentric(const glm::vec3& barycentric) const;
        bool checkVertexIntersection(const Ray* ray, const glm::vec3& vertex, float epsilon) const;
        bool checkEdgeIntersection(const Ray* ray, const glm::vec3& v1, const glm::vec3& v2, float epsilon) const;
        std::vector<int> getFurthestVertices(const glm::vec3& positon) const override {}
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const override {}
        glm::vec3 worldToBarycentric(const glm::vec3& worldPoint) const;
        glm::vec3 barycentricToWorld(const glm::vec3& barycentric) const;
}