#pragma once

#include "collision/shapes/ColliderFactory.hpp"
#include "collision/shapes/Triangle.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"

class TriangleEntityBuilder {
   public:
    TriangleEntityBuilder() = default;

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

    entt::entity buildEntity(entt::registry& reg) const {
        entt::entity e = reg.create();
        ShapeData& shapeData = reg.emplace<ShapeData>(e);
        TriangleData triangleData = ColliderFactory::addTriangle(reg, e);
        triangleData.vertices[0] = vertices[0];
        triangleData.vertices[1] = vertices[1];
        triangleData.vertices[2] = vertices[2];
        triangleData.indices[0] = indices[0];
        triangleData.indices[1] = indices[1];
        triangleData.indices[2] = indices[2];
        Triangle::defineBoundingVolume(triangleData);
        shapeData.data = triangleData;
        return e;
    }
};