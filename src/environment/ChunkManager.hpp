#pragma once
#include "ChunkGenerationPipeline.hpp"
#include "GridHelper.hpp"
#include "TerrainConfig.hpp"
#include "core/PrecompiledHeader.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"

class Triangle;
class StaticTriangleSource;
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
    // Tears down and rebuilds every chunk/collision/GL structure sized off
    // TerrainConfig::triangleCount, then reprimes the world around the camera. Called when
    // Triangle Count is changed live from the debug panel's Terrain tab.
    void regenerateTerrain();
    void lookAhead(int lookUpRadius);
    void destructGrids();
    bool chunkExistsDeployed(const glm::ivec2& gridCoords) const;

    uint32_t hash(uint32_t x);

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

    bool isLoaded = false;
    bool isLoading = false;
    int totalChunksLoading = 0;
    int totalChunksLoaded = 0;

    glm::vec2 currentGridMax;
    glm::vec2 currentGridMin;

    CollisionShapeGrid* getTerrainAt(const glm::vec3& worldPosition);

    std::vector<glm::vec3>& getChunkVertices() { return chunkVertices; }

    ChunkModel chunkModel;
    ChunkModel& getChunkModel() { return chunkModel; }

    std::unordered_map<glm::ivec2, std::unique_ptr<CollisionShapeGrid>, PairHash_1>
        chunkCollisionGrid;
    std::unordered_set<glm::ivec2, PairHash_1> loadedChunks;
    std::vector<glm::vec3> chunkVertices;
    ChunkGenerationPipeline genPipeline =
        ChunkGenerationPipeline(chunkCollisionGrid, loadedChunks, chunkModel);
};
