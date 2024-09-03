#include "TerrainTriangle.h"

TerrainTriangle::TerrainTriangle() : CollisionObject(VolumeType::Triangle) {

}

TerrainTriangle::TerrainTriangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC,
                                 int indexA, int indexB, int indexC) :
    CollisionObject(CollisionType::TerrainTriangle),
    Triangle(vertexA, vertexB, vertexC),
    triangleVertices({{vertexA, indexA}, {vertexB, indexB}, {vertexC, indexC}}) {
        
        adjacentTriangles[0] = adjacentTriangles[1] = adjacentTriangles[2] = nullptr;
}

Model* TerrainTriangle::createModel() {

}

void TerrainTriangle::createModel() {
    triangleModel = new Model()
}
