#pragma once

#include <deque>
#include <future>

#include "core/PrecompiledHeader.hpp"
#include "environment/TerrainSerializer.hpp"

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
                            int gridSize, int triangleCount, TerrainSerializer& terrainSerializer,
                            int maxChunksPerIteration = 10);
    ~ChunkGenerationPipeline();

    void init();
    void addChunkCreationTask(const ChunkTask& task);
    void processAttributeGenerationQueue();
    void completeAttributeGenerationQueue();
    void runIfNeeded();
    void sendTerrainToRenderer(Chunk* chunk);
    bool chunkExists(const glm::ivec2& gridCoords) const;
    void updateWorldBounds(float chunkMinX, float chunkMinZ, float chunkMaxX, float chunkMaxZ);
    float getGlobalMinHeight() const;
    float getGlobalMaxHeight() const;

    Chunk* loadChunkAtPosition(const glm::ivec2& gridCoords);
    Chunk* loadChunkFromBinary();

    void runPostProcessing();

    std::deque<ChunkTask> creationTaskQueue;

    std::deque<ChunkTask> attributeGenerationQueue;

    std::vector<std::future<Chunk*>> attributeGenerationFutures;
    std::unordered_set<glm::ivec2, PairHash_1> processingChunks;
    std::unordered_map<glm::ivec2, Chunk*, PairHash_1>& chunkGrid;

    TerrainMeshGenerator* terrainMeshGenerator;
    TerrainSerializer& terrainSerializer;

    bool isLoading = false;
    bool isLoaded = false;
    bool isAlreadySerialized = false;
    int totalChunksLoaded;
    int totalChunksLoading;
    float lookUpRadius;

    int gridSize;
    int triangleCount;
    bool useTriangleStrips = false;
    int maxChunksPerIteration;
    int currentChunkIteration;

    glm::vec2 worldMin;
    glm::vec2 worldMax;
};
