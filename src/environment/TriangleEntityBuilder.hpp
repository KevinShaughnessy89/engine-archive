#pragma once

#include "collision/shapes/ColliderFactory.hpp"
#include "collision/shapes/Triangle.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"

class TriangleEntityBuilder {
   public:
    TriangleEntityBuilder() = default;
    static uint32_t nextTriangleID = 0;

    std::array<glm::vec3, 3> vertices;
    std::array<unsigned int, 3> indices;

    void addData(glm::vec3 vertexA, glm::vec3 vertexB, glm::vec3 vertexC, unsigned int indexA,
                 unsigned int indexB, unsigned int indexC) {
        vertices[0] = vertexA;
        vertices[1] = vertexB;
        vertices[2] = vertexC;
        indices[0] = indexA;
        indices[1] = indexB;
        indices[2] = indexC;
    }

    uint32_t buildEntity(entt::registry& reg) const {
        uint32_t triangleID = nextTriangleID++;
        TriangleData triangleData = TriangleData();
        triangleData.triangleIndex = triangleID;
        triangleData.vertices[0] = vertices[0];
        triangleData.vertices[1] = vertices[1];
        triangleData.vertices[2] = vertices[2];
        triangleData.indices[0] = indices[0];
        triangleData.indices[1] = indices[1];
        triangleData.indices[2] = indices[2];
        Triangle::defineBoundingVolume(triangleData);
        return triangleID;
    }
};