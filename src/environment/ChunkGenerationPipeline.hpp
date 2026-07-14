#pragma once
#include <deque>
#include <future>
#include <unordered_set>
#include <vector>

#include "TerrainConfig.hpp"
#include "common/PairHash.hpp"
#include "environment/CollisionShapeGrid.hpp"
#include "environment/TerrainAssetFactory.hpp"
#include "environment/TerrainSerializer.hpp"
#include "rendering/ChunkModel.hpp"

class TerrainMeshGenerator;
struct TerrainMeshData;
class Chunk;

struct ChunkTask {
    glm::ivec2 gridCoords = glm::ivec2(0);
    bool isGenerated = false;

    ChunkTask(glm::ivec2 gridCoords) : gridCoords(gridCoords) {}
};

class ChunkGenerationPipeline {
   public:
    ChunkGenerationPipeline(std::unordered_map<glm::ivec2, std::unique_ptr<CollisionShapeGrid>,
                                               PairHash_1>& chunkCollisionGrid,
                            std::unordered_set<glm::ivec2, PairHash_1>& loadedChunks,
                            ChunkModel& chunkModel, int maxChunksPerIteration = 10);
    ~ChunkGenerationPipeline();

    TerrainSerializer terrainSerializer;
    TerrainAssetFactory terrainAssetFactory;

    void init();
    void addChunkCreationTask(const ChunkTask& task);
    void createChunk(TerrainMeshData& meshData);
    void processAttributeGenerationQueue();
    void completeAttributeGenerationQueue();
    void runIfNeeded();
    bool chunkExists(const glm::ivec2& gridCoords) const;
    void updateWorldBounds(float chunkMinX, float chunkMinZ, float chunkMaxX, float chunkMaxZ);

    TerrainMeshData loadChunkAtPosition(const glm::ivec2& gridCoords);
    TerrainMeshData loadChunkFromBinary(const glm::ivec2& gridCoords);

    void runPostProcessing();

    std::deque<ChunkTask> creationTaskQueue;

    std::deque<ChunkTask> attributeGenerationQueue;

    std::vector<std::future<TerrainMeshData>> attributeGenerationFutures;
    std::unordered_set<glm::ivec2, PairHash_1> processingChunks;
    std::unordered_map<glm::ivec2, std::unique_ptr<CollisionShapeGrid>, PairHash_1>&
        chunkCollisionGrid;
    std::unordered_set<glm::ivec2, PairHash_1>& loadedChunks;

    TerrainMeshGenerator* terrainMeshGenerator;
    ChunkModel& chunkModel;

    bool isLoading = false;
    bool isLoaded = false;
    int totalChunksLoaded;
    int totalChunksLoading;
    float lookUpRadius = TerrainConfig::gridSize;

    int maxChunksPerIteration;
    int currentChunkIteration;
};
