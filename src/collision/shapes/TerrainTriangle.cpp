#include "TerrainTriangle.hpp"
#include "rendering/Texture.hpp"
#include "rendering/Model.hpp"

TerrainTriangle::TerrainTriangle() : CollisionObject(CollisionType::TerrainTriangle) {

}

TerrainTriangle::TerrainTriangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC,
                                 int indexA, int indexB, int indexC) :
    CollisionObject(CollisionType::TerrainTriangle),
    Triangle(vertexA, vertexB, vertexC, indexA, indexB, indexC) {
        
        terrainVertices[0] = {indexA, vertexA, glm::vec3(0.0f), glm::vec2(0.0f), glm::vec3(0.0f)};
        terrainVertices[0] = {indexB, vertexB, glm::vec3(0.0f), glm::vec2(0.0f), glm::vec3(0.0f)};
        terrainVertices[0] = {indexC, vertexC, glm::vec3(0.0f), glm::vec2(0.0f), glm::vec3(0.0f)};
        adjacentTriangles[0] = nullptr;
        adjacentTriangles[1] = nullptr;
        adjacentTriangles[2] = nullptr;
}