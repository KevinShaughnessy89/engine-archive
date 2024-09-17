#include "TerrainTriangle.hpp"
#include "rendering/Texture.hpp"
#include "rendering/Model.hpp"

TerrainTriangle::TerrainTriangle() : CollisionObject(CollisionType::TerrainTriangle) {

}

TerrainTriangle::TerrainTriangle(glm::vec3 vertexA, glm::vec3 vertexB, glm::vec3 vertexC,
                                 int indexA, int indexB, int indexC) :
    CollisionObject(CollisionType::TerrainTriangle),
    Triangle(vertexA, vertexB, vertexC, indexA, indexB, indexC) {
        adjacentTriangles[0] = nullptr;
        adjacentTriangles[1] = nullptr;
        adjacentTriangles[2] = nullptr;
}