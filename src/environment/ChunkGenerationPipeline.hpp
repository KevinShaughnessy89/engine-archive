#pragma once

#include <deque>
#include <future>

#include "core/PrecompiledHeader.hpp"

// Forward declarations (define these properly in their own headers)
class Chunk;
struct ChunkTask;
class TerrainMeshGenerator;
struct TerrainMeshData;
class TerrainGrid;

// Assume PairHash_1 is defined somewhere accessible
// extern template struct PairHash_1; // if needed

struct PairHash_1 {
    std::size_t operator()(const glm::ivec2& p) const {
        // Combine the hash of the first and second elements
        auto hash1 = std::hash<int>{}(p.x);
        auto hash2 = std::hash<int>{}(p.y);
        return hash1 ^ (hash2 << 1);
    }
};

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
    void sendTerrainToRenderer(Chunk* chunk);
    Chunk* loadChunkAtPosition(const glm::ivec2& gridCoords);

   private:
    std::deque<ChunkTask> attributeGenerationQueue;

   public:
    std::vector<std::future<Chunk*>> attributeGenerationFutures;
    std::unordered_set<glm::ivec2, PairHash_1> processingChunks;
    std::unordered_map<glm::ivec2, Chunk*, PairHash_1>& chunkGrid;

    TerrainMeshGenerator* terrainMeshGenerator;

    // State mirrored from original usage
    bool isLoading;
    bool isLoaded;
    int totalChunksLoaded;
    int totalChunksLoading;
    float lookUpRadius;

    int gridSize;
    int triangleCount = 4;
    bool useTriangleStrips = false;
    int maxChunksPerIteration;
    int currentChunkIteration;
};
