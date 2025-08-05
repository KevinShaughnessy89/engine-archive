#pragma once

#include <deque>
#include <future>

#include "GLM_Hashmap.hpp"
#include "GlobalVertexPool.hpp"
#include "TerrainMeshGeneratorStructs.hpp"
#include "core/PrecompiledHeader.hpp"

// Forward declarations (define these properly in their own headers)
class Chunk;
struct ChunkTask;
class TerrainMeshGenerator;
struct TerrainMeshData;
class TerrainGrid;
class Terrain;

struct ChunkTask {
    glm::ivec2 gridCoords = glm::ivec2(0);
    glm::vec2 closestCoords = glm::vec2(0.0f);
    bool isGenerated = false;

    ChunkTask(glm::ivec2 gridCoords, glm::vec2 closestCoords)
        : gridCoords(gridCoords), closestCoords(closestCoords) {}
};

class ChunkGenerationPipeline {
   public:
    ChunkGenerationPipeline(std::unordered_map<glm::ivec2, Chunk*, PairHash_1>& chunkGrid,
                            int gridSize, int maxChunksPerIteration = 10);
    ~ChunkGenerationPipeline();

    void addChunkCreationTask(const ChunkTask& task);
    void processAttributeGenerationQueue();
    void runIfNeeded();
    bool chunkExists(const glm::ivec2& gridCoords) const;
    void processesCompletedChunks();
    void sendTerrainToRenderer(Terrain* terrain);
    void rebuildTerrain();
    Chunk* loadChunkAtPosition(const glm::ivec2& gridCoords);

    Terrain* getTerrain() { return terrain; }
    TerrainMeshData& getMeshData() { return meshData; }
    TerrainMeshGenerator* terrainMeshGenerator;

   private:
    std::deque<ChunkTask> attributeGenerationQueue;

   public:
    std::vector<std::future<Chunk*>> attributeGenerationFutures;
    std::unordered_map<glm::ivec2, Chunk*, PairHash_1> processingChunks;
    std::unordered_map<glm::ivec2, Chunk*, PairHash_1>& chunkGrid;

    GlobalVertexPool vertexPool;
    TerrainMeshData meshData;

    Terrain* terrain;

    // State mirrored from original usage
    bool isLoading;
    bool isLoaded;
    int totalChunksLoaded;
    int totalChunksLoading;
    float lookUpRadius;

    int gridSize = 32;
    int triangleCount = 4;
    bool useTriangleStrips = false;
    int maxChunksPerIteration;
    int currentChunkIteration;
};
