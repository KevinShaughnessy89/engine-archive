#pragma once

#include <atomic>

#include "core/PrecompiledHeader.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"

class TerrainTriangle;
class Terrain;
class TerrainMeshGenerator;
class TerrainGrid;

struct Chunk {
    glm::ivec2 gridCoords;

    Terrain* terrain = nullptr;

    TerrainGrid* terrainGrid = nullptr;

    static constexpr int size = 2;
    int triangleCount = 16;

    bool attributeGenerationCompleted = false;
    bool meshWeldingCompleted = false;
    bool addedToRenderer = false;
    std::atomic<bool> seamRightWelded{false};    // +X
    std::atomic<bool> seamForwardWelded{false};  // +Z (or +Y depending on your axis)
    std::shared_mutex mutex;                     // protects chunk access if needed

    int minX, maxX, minZ, maxZ;
    TerrainMeshData meshData;

    Chunk(TerrainMeshData meshData, TerrainGrid* terrainGrid, glm::ivec2 gridCoords)
        : meshData(meshData), gridCoords(gridCoords), terrainGrid(terrainGrid) {
        minX = gridCoords.x * size;
        maxX = gridCoords.x * size + size;
        minZ = gridCoords.y * size;
        maxZ = gridCoords.y * size + size;
        attributeGenerationCompleted = true;
    }

    std::vector<TerrainTriangle*> getTerrainTriangles();

    bool Chunk::generateTerrain(TerrainMeshGenerator* meshGenerator) {
        Model* terrainModel = meshGenerator->createModelFromMeshData(meshData);
        this->terrain = new Terrain(terrainModel, meshData.triangles, terrainGrid, size, minX, maxX,
                                    minZ, maxZ, triangleCount);

        if (terrainModel && terrain) {
            attributeGenerationCompleted = true;
            return true;
        }
        return false;
    }

    static glm::ivec2 worldToChunkIndex(glm::vec3 worldCoordinates) {
        return {static_cast<int>(std::floor(worldCoordinates.x / size)),
                static_cast<int>(std::floor(worldCoordinates.z / size))};
    }

    static glm::vec2 chunkIndexToWorldOrigin(int chunkX, int chunkZ) {
        return {chunkX * size, chunkZ * size};
    }

    glm::ivec2 worldToLocal(glm::vec3 worldCoordinates) {
        return {static_cast<int>(worldCoordinates.x - minX),
                static_cast<int>(worldCoordinates.z - minZ)};
    }

    glm::vec2 localToWorld(glm::vec3 localCoordinates) const {
        return {minX + localCoordinates.x, minX + localCoordinates.z};
    }

    std::string getKey() const {
        return std::to_string(gridCoords.x) + "," + std::to_string(gridCoords.y);
    }
};