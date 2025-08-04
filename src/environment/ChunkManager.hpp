#pragma once

#include "Chunk.hpp"
#include "ChunkGenerationPipeline.hpp"
#include "core/PrecompiledHeader.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"

class TerrainTriangle;
class Terrain;
class TerrainMeshGenerator;
class TerrainGrid;
class HeightMapGenerator;

class ChunkManager {
   public:
    ChunkManager() : genPipeline(chunkGrid, gridSize) {}
    ~ChunkManager() = default;
    uint32_t currentSeed;
    void update();
    void init();
    void sendTerrainToRenderer(Chunk* chunk);
    void lookAhead();
    bool chunkExistsDeployed(const glm::ivec2& gridCoords) const;
    bool getIsLoading() { return genPipeline.isLoading; }

    std::vector<TerrainTriangle*> getAdjacentGridTriangles(const glm::vec3 worldPosition);
    Terrain* getTerrainAt(const glm::vec3& position);
    Terrain* getCurrentTerrain();
    Chunk* getChunk(const glm::vec3& worldPosition);
    uint32_t hash(uint32_t x);
    std::vector<std::vector<float>> getHeightMap(glm::vec3 worldPosition);

    float getLoadingProgress() {
        // totalChunksLoading == total to load; totalChunksLoaded == finished
        int total = genPipeline.totalChunksLoading;
        int loaded = genPipeline.totalChunksLoaded;
        if (total == 0) {
            return 1.0f;  // nothing to load → consider progress complete
        }
        float progress = (float)loaded / (float)total;
        std::cout << "progress: " << progress << std::endl;
        return std::clamp(progress, 0.0f, 1.0f);
    }

    void startIfNeeded() {
        if (!genPipeline.isLoaded && !genPipeline.isLoading) {
            init();
        }
    }

    bool getIsLoaded() { return genPipeline.isLoaded; }

   private:
    Chunk* loadChunkAtPosition(const glm::ivec2& gridCoords);
    std::vector<glm::vec2> globalUVs;

    int gridSize = 2;
    int lookUpRadius = 20;
    // Index based
    int triangleCount = 4;
    bool useTriangleStrips = false;

    Terrain* currentTerrain;
    glm::vec2 currentGridMax;
    glm::vec2 currentGridMin;

    std::unordered_map<glm::ivec2, Chunk*, PairHash_1> chunkGrid;
    ChunkGenerationPipeline genPipeline;
};