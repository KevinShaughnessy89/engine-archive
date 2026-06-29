#pragma once
#include "ChunkGenerationPipeline.hpp"
#include "TerrainConfig.hpp"
#include "TerrainSerializer.hpp"
#include "core/PrecompiledHeader.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"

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

    static glm::ivec2 worldToChunkIndex(glm::vec3 worldCoordinates);
    static glm::vec2 chunkIndexToWorldOrigin(int chunkX, int chunkZ);

    StaticGeometrySource* getTerrainAt(const glm::vec3& position);

    std::unordered_map<glm::ivec2, std::unique_ptr<StaticGeometrySource>, PairHash_1> chunkGrid;
    ChunkGenerationPipeline genPipeline = ChunkGenerationPipeline(chunkGrid);
};
