#pragma once

#include "core/PrecompiledHeader.hpp"
#include "collision/CollisionObject.hpp"
#include "collision/shapes/Triangle.hpp"

class Texture;
class Model;

class TerrainTriangle : public CollisionObject, public Triangle {

struct TerrainVertex {
    int index;
    glm::vec3 position;
    glm::vec3 smoothNormal;
    glm::vec2 textureUV;
    glm::vec3 tangent;
    glm::vec3 bitangent;
};

    public:
        TerrainTriangle();
        TerrainTriangle* adjacentTriangles[3];
        TerrainVertex terrainVertices[3];
        Texture* texture;
        Model* triangleModel;
        TerrainTriangle(
            const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC, 
            int indexA, int indexB, int indexC
        );
};
