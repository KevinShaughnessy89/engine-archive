#pragma once
#include "core/PrecompiledHeader.hpp"

#include "Chunk.hpp"
#include "ChunkGenerationPipeline.hpp"
#include "TerrainSerializer.hpp"
#include "TerrainConfig.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"
#include "collision/ICollisionProvider.hpp"

class Triangle;
class StaticGeometrySource;
class TerrainMeshGenerator;
class TriangleGrid;
class HeightMapGenerator;

class ChunkManager {
   public:
    ChunkManager() {}
    ~ChunkManager() = default;
    uint32_t currentSeed;
    void update();
    void init();
    void lookAhead();
    bool chunkExistsDeployed(const glm::ivec2& gridCoords) const;

    std::vector<Triangle*> getAdjacentGridTriangles(const glm::vec3 worldPosition);
    StaticGeometrySource* getTerrainAt(const glm::vec3& position);
    StaticGeometrySource* getCurrentTerrain();
    Chunk* getChunk(const glm::vec3& worldPosition);
    uint32_t hash(uint32_t x);
    std::vector<std::vector<float>> getHeightMap(glm::vec3 worldPosition);
    float getGlobalMinHeight();
    float getGlobalMaxHeight();

    float getLoadingProgress() {
        if (!genPipeline.isLoaded && !genPipeline.isLoading) return 0.f;
        int total = genPipeline.totalChunksLoading;
        int loaded = genPipeline.totalChunksLoaded;
        if (total == 0) {
            return 1.0f;  // nothing to load â†’ consider progress complete
        }
        float progress = (float)loaded / (float)total;
        return std::clamp(progress, 0.0f, 1.0f);
    }

    bool getIsLoading() { return genPipeline.isLoading; }

    void startIfNeeded() {
        if (!genPipeline.isLoaded && !genPipeline.isLoading) {
            init();
        }
    }

    glm::vec2 getWorldMin() { return genPipeline.worldMin; }

    glm::vec2 getWorldMax() { return genPipeline.worldMax; }

    int getGridSize() { return gridSize; }

    int gridSize = TerrainConfig::gridSize; // should be kept in sync with Chunk::size
    int lookUpRadius = TerrainConfig::gridSize; // should be kept in sync with Chunk::size
    int triangleCount = TerrainConfig::triangleCount; // should be kept in sync with Chunk::triangleCount
    bool useTriangleStrips = TerrainConfig::useTriangleStrips;
    bool isLoaded = false;
    bool isLoading = false;
    int totalChunksLoading = 0;
    int totalChunksLoaded = 0;

    Terrain* currentTerrain;
    glm::vec2 currentGridMax;
    glm::vec2 currentGridMin;

    std::unordered_map<glm::ivec2, Chunk*, PairHash_1> chunkGrid;
    TerrainSerializer terrainSerializer;
    ChunkGenerationPipeline genPipeline =
        ChunkGenerationPipeline(chunkGrid, gridSize, triangleCount, terrainSerializer);
};
