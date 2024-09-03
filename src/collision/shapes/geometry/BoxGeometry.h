#pragma once

class BoxGeometry : public GeometryObject {

    public:
        std::vector<glm::vec3> initialCorners;
        std::vector<glm::vec3> currentCorners;
        glm::vec3 initialCenter;
        glm::vec3 currentCenter;
        static const std::vector<std::pair<int, int>> edgeIndices;
        static const std::vector<EdgeSet> oppositeFaceIndices;
        glm::vec3 halfExtents;
        glm::vec3 min;
        glm::vec3 max;
        void defineBoundingVolumes(Model* objectModel) override;
        void update(PhysicsObject* obj) override;
        FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override;
        glm::vec3 calculateLocalCoordinates(const glm::vec3& P) const;
        void projectBoxOntoAxis(const glm::vec3& axis, float& max, float& min) const;
        bool testAxisSeparation(const glm::vec3& axis, const Triangle* triangle) const;
        bool containsPoint(const glm::vec3& point) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override;
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const override;
        std::vector<int> getFurthestVertices(const glm::vec3& point) const override;
        void render(const ShaderProgram* shader, AssetType assetType) override;
}