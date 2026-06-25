#pragma once
#include "CollisionShapeGrid.hpp"
#include "core/PrecompiledHeader.hpp"

#include "environment/TerrainMeshGeneratorStructs.hpp"
#include "TerrainConfig.hpp"
#include "StaticGeometrySource.hpp"
#include "CollisionShapeGrid.hpp"

class TerrainMeshGenerator;
class TerrainGrid;

struct Chunk {
   public:
    glm::ivec2 gridCoords;

    StaticGeometrySource* terrain = nullptr;
    CollisionShapeGrid* terrainGrid = nullptr;

    static constexpr int size = TerrainConfig::gridSize; // should be kept in sync with ChunkManager::gridSize
    int triangleCount = TerrainConfig::triangleCount; // should be kept in sync with ChunkManager::triangleCount

    bool attributeGenerationCompleted = false;
    bool addedToRenderer = false;
    bool terrainGenerated = false;

    int minX, maxX, minZ, maxZ;
    TerrainMeshData meshData;

    Chunk(TerrainMeshData meshData, CollisionShapeGrid* terrainGrid, glm::ivec2 gridCoords);
    Chunk(StaticGeometrySource* terrain);

    std::vector<CollisionShape*> getTerrainTriangles();

    bool generateTerrain(TerrainMeshGenerator* meshGenerator);

    static glm::ivec2 worldToChunkIndex(glm::vec3 worldCoordinates);
    static glm::vec2 chunkIndexToWorldOrigin(int chunkX, int chunkZ);

    glm::ivec2 worldToLocal(glm::vec3 worldCoordinates);
    glm::vec2 localToWorld(glm::vec3 localCoordinates) const;

    std::string getKey() const;
    StaticGeometrySource* getTerrain() { return terrain; }
    Model* getModel() { return terrain->model.get(); }
};
