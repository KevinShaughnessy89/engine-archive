#include "core/PrecompiledHeader.hpp"
#include "TerrainTriangle.hpp"

#include "rendering/Model.hpp"
#include "rendering/Texture.hpp"

TerrainTriangle::TerrainTriangle() : CollisionObject(CollisionType::Triangle) {
}

TerrainTriangle::TerrainTriangle(glm::vec3 vertexA, glm::vec3 vertexB, glm::vec3 vertexC,
                                 int indexA, int indexB, int indexC)
    : CollisionObject(CollisionType::Triangle),
      Triangle(vertexA, vertexB, vertexC, indexA, indexB, indexC) {
    adjacentTriangles[0] = nullptr;
    adjacentTriangles[1] = nullptr;
    adjacentTriangles[2] = nullptr;

    initCollisionObject(calculateGeometricData());
}

TerrainTriangle::TerrainTriangle(glm::vec3 vertexA, glm::vec3 vertexB, glm::vec3 vertexC,
                                 int indexA, int indexB, int indexC, TerrainTriangle* adjacentAB,
                                 TerrainTriangle* adjacentBC, TerrainTriangle* adjacentCA)
    : CollisionObject(CollisionType::Triangle),
      Triangle(vertexA, vertexB, vertexC, indexA, indexB, indexC) {
    adjacentTriangles[0] = adjacentAB;
    adjacentTriangles[1] = adjacentBC;
    adjacentTriangles[2] = adjacentCA;

    initCollisionObject(calculateGeometricData());
}

void TerrainTriangle::initCollisionObject(GeometricData geoData) {
    defineBoundingVolume(geoData);
}

GeometricData TerrainTriangle::calculateGeometricData() {
    GeometricData geoData;
    geoData.min = this->min;
    geoData.max = this->max;
    return geoData;
}
