#include "environment/Chunk.hpp"

#include "TerrainMeshGenerator.hpp"
#include "core/PrecompiledHeader.hpp"
#include "environment/StaticGeometrySource.hpp"
#include "rendering/Model.hpp"

Chunk::Chunk(TerrainMeshData meshData, glm::ivec2 gridCoords)
    : meshData(meshData), gridCoords(gridCoords) {
    minX = gridCoords.x * size;
    maxX = gridCoords.x * size + size;
    minZ = gridCoords.y * size;
    maxZ = gridCoords.y * size + size;
    attributeGenerationCompleted = true;
    terrainGenerated = false;
}

Chunk::Chunk(StaticGeometrySource* terrain) {
    this->terrain = terrain;
    this->gridCoords = Chunk::worldToChunkIndex(glm::vec3(terrain->minX, 0.0f, terrain->minZ));
    this->minX = terrain->minX;
    this->maxX = terrain->maxX;
    this->minZ = terrain->minZ;
    this->maxZ = terrain->maxZ;
    attributeGenerationCompleted = true;
    terrainGenerated = true;
}

std::vector<entt::entity> Chunk::getTerrainTriangles() {
    return terrain->getAllObjects();
}

bool Chunk::generateTerrain(TerrainMeshGenerator* meshGenerator) {
    std::unique_ptr<Model> terrainModel = meshGenerator->createModelFromMeshData(meshData);
    this->terrain = new StaticGeometrySource(std::move(terrainModel), meshData.triangles, size,
                                             minX, maxX, minZ, maxZ, triangleCount);

    if (terrainModel && terrain) {
        return true;
    }

    return false;
}

glm::ivec2 Chunk::worldToChunkIndex(glm::vec3 worldCoordinates) {
    return {static_cast<int>(std::floor(worldCoordinates.x / size)),
            static_cast<int>(std::floor(worldCoordinates.z / size))};
}

glm::vec2 Chunk::chunkIndexToWorldOrigin(int chunkX, int chunkZ) {
    return {chunkX * size, chunkZ * size};
}

glm::ivec2 Chunk::worldToLocal(glm::vec3 worldCoordinates) {
    return {static_cast<int>(worldCoordinates.x - minX),
            static_cast<int>(worldCoordinates.z - minZ)};
}

glm::vec2 Chunk::localToWorld(glm::vec3 localCoordinates) const {
    return {minX + localCoordinates.x, minX + localCoordinates.z};
}

std::string Chunk::getKey() const {
    return std::to_string(gridCoords.x) + "," + std::to_string(gridCoords.y);
}
