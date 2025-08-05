#pragma once

#include <atomic>

#include "TerrainMeshGeneratorStructs.hpp"
#include "core/PrecompiledHeader.hpp"

struct Chunk {
    glm::ivec2 gridCoords;

    static constexpr int size = 2;
    int triangleCount = 16;

    int startIndex = 0;
    int endIndex = 0;

    TerrainMeshData meshData;

    bool attributeGenerationCompleted = false;
    bool addedToRenderer = false;

    int minX, maxX, minZ, maxZ;

    Chunk(glm::ivec2 gridCoords) : gridCoords(gridCoords) {
        minX = gridCoords.x * size;
        maxX = gridCoords.x * size + size;
        minZ = gridCoords.y * size;
        maxZ = gridCoords.y * size + size;
        startIndex = (gridCoords.y * size + gridCoords.x) * pow(triangleCount + 1, 2);
        endIndex = startIndex + pow(triangleCount + 1, 2);
    }

    Chunk(TerrainMeshData meshData, glm::ivec2 gridCoords) : Chunk(gridCoords) {
        this->meshData = meshData;
    }

    void setMeshData(TerrainMeshData meshData) { this->meshData = meshData; }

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
