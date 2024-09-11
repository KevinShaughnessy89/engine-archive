#pragma once

#include "collision/shapes/geometry/GeometryObject.hpp"

class Model;
class PhysicsObject;

using EdgeSet = std::pair<std::pair<int, int>, std::array<std::pair<int, int>, 2>>;

class BoxGeometry : public GeometryObject {

    public:
        BoxGeometry();
        BoxGeometry(glm::vec3 initialCenter, glm::vec3 halfExtents) : initialCenter(initialCenter), halfExtents(halfExtents) {}
        std::vector<glm::vec3> initialCorners;
        std::vector<glm::vec3> currentCorners;
        glm::vec3 initialCenter;
        glm::vec3 currentCenter;
        static const std::vector<std::pair<int, int>> edgeIndices;
        std::vector<EdgeSet> oppositeFaceIndices;
        glm::vec3 halfExtents;
        glm::vec3 min;
        glm::vec3 max;
        void defineBoundingVolume(Model* objectModel) override;
        void update(PhysicsObject* obj) override;
        glm::vec3 calculateLocalCoordinates(const glm::vec3& P) const;
        void projectBoxOntoAxis(const glm::vec3& axis, float& max, float& min) const;
        bool testAxisSeparation(const glm::vec3& axis, const std::vector<glm::vec3>& points) const;
        bool containsPoint(const glm::vec3& point) const;
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const;
        std::vector<int> getFurthestVertices(const glm::vec3& point) const;
        std::vector<glm::vec3> getEdges() const;
};