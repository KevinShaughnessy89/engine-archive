#include "TerrainTriangle.h"

TerrainTriangle::TerrainTriangle(Triangle* triangle) : CollisionObject(VolumeType::Triangle, VolumeType::Triangle) {
    this->narrowBV = triangle;
    this->broadBV = triangle;
}

TerrainTriangle::TerrainTriangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC,
    int indexA, int indexB, int indexC)  {
    Triangle* newTriangle = new Triangle(vertexA, vertexB, vertexC)
    this->narrowBV = newTriangle;
    this->broadBV = newTriangle;
    adjacentTriangles[0] = adjacentTriangles[1] = adjacentTriangles[2] = nullptr;
}
    TerrainTriangle::TerrainTriangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC) {
    Triangle* newTriangle = new Triangle(vertexA, vertexB, vertexC);
    this->narrowBV = newTriangle;
    this->broadBV = newTriangle;
    adjacentTriangles[0] = adjacentTriangles[1] = adjacentTriangles[2] = nullptr;
}

