#pragma once
#include "core/PrecompiledHeader.hpp"


#include "environment/TerrainMeshGeneratorStructs.hpp"
#include "TerrainConfig.hpp"

class TerrainTriangle;
class Terrain;
class TerrainMeshGenerator;
class TerrainGrid;

struct Chunk {
   public:
    glm::ivec2 gridCoords;

    Terrain* terrain = nullptr;
    TerrainGrid* terrainGrid = nullptr;

    static constexpr int size = TerrainConfig::gridSize; // should be kept in sync with ChunkManager::gridSize
    int triangleCount = TerrainConfig::triangleCount; // should be kept in sync with ChunkManager::triangleCount

    bool attributeGenerationCompleted = false;
    bool addedToRenderer = false;
    bool terrainGenerated = false;

    int minX, maxX, minZ, maxZ;
    TerrainMeshData meshData;

    Chunk(TerrainMeshData meshData, TerrainGrid* terrainGrid, glm::ivec2 gridCoords);
    Chunk(Terrain* terrain);

    std::vector<TerrainTriangle*> getTerrainTriangles();

    bool generateTerrain(TerrainMeshGenerator* meshGenerator);

    static glm::ivec2 worldToChunkIndex(glm::vec3 worldCoordinates);
    static glm::vec2 chunkIndexToWorldOrigin(int chunkX, int chunkZ);

    glm::ivec2 worldToLocal(glm::vec3 worldCoordinates);
    glm::vec2 localToWorld(glm::vec3 localCoordinates) const;

    std::string getKey() const;
    Terrain* getTerrain() { return terrain; }
};
