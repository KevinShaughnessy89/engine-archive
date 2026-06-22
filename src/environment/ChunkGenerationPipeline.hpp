#pragma once
#include "core/PrecompiledHeader.hpp"

#include <deque>
#include <future>

#include "common/PairHash.hpp"
#include "TerrainConfig.hpp"

#include "environment/TerrainSerializer.hpp"

struct Chunk;
class TerrainMeshGenerator;
struct TerrainMeshData;
class TerrainGrid;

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
    Chunk* loadChunkFromBinary(const glm::ivec2& gridCoords);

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
    int totalChunksLoaded;
    int totalChunksLoading;
    float lookUpRadius = TerrainConfig::gridSize; // should be kept in sync with ChunkManager::lookUpRadius

    int gridSize = TerrainConfig::gridSize; // should be kept in sync with Chunk::size
    int triangleCount = TerrainConfig::triangleCount; // should be kept in sync with Chunk::triangleCount
    bool useTriangleStrips = TerrainConfig::useTriangleStrips;
    int maxChunksPerIteration;
    int currentChunkIteration;

    glm::vec2 worldMin;
    glm::vec2 worldMax;
};
