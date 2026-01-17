#include "ChunkGenerationPipeline.hpp"

#include "Chunk.hpp"
#include "Terrain.hpp"
#include "TerrainFileHeader.hpp"
#include "TerrainGrid.hpp"
#include "TerrainMeshGenerator.hpp"
#include "TerrainTriangle.hpp"
#include "core/Config.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"

// Forward declarations for external helpers if not included elsewhere.
// If these are in other headers, include those instead.
void sendTerrainToRenderer(Chunk*);  // or include the appropriate header

ChunkGenerationPipeline::ChunkGenerationPipeline(
    std::unordered_map<glm::ivec2, Chunk*, PairHash_1>& chunkGrid, int gridSize, int triangleCount,
    TerrainSerializer& terrainSerializer, int maxChunksPerIteration)
    : chunkGrid(chunkGrid),
      terrainSerializer(terrainSerializer),
      terrainMeshGenerator(terrainMeshGenerator),
      isLoading(false),
      totalChunksLoaded(0),
      totalChunksLoading(0),
      lookUpRadius(0.0f),
      gridSize(gridSize),
      triangleCount(triangleCount),
      maxChunksPerIteration(maxChunksPerIteration),
      currentChunkIteration(0) {
    terrainMeshGenerator = new TerrainMeshGenerator(triangleCount, useTriangleStrips);
    isAlreadySerialized = terrainSerializer.fileExists();
}

ChunkGenerationPipeline::~ChunkGenerationPipeline() = default;

void ChunkGenerationPipeline::init() {
    isLoading = true;
    isLoaded = false;

    if (isAlreadySerialized) {
        while (isLoaded == false) {
            std::cout << "Loading chunk from data..." << std::endl;
            totalChunksLoading++;
            Chunk* next = loadChunkFromBinary();
            if (next != nullptr) {
                chunkGrid[next->gridCoords] = next;
                sendTerrainToRenderer(next);
                totalChunksLoaded++;
                totalChunksLoading--;
            } else {
                isLoaded = true;
                isLoading = false;
                return;
            }
        }
    }
}

void ChunkGenerationPipeline::runIfNeeded() {
    if (attributeGenerationQueue.empty() && attributeGenerationFutures.empty()) return;

    processAttributeGenerationQueue();
    completeAttributeGenerationQueue();
}

void ChunkGenerationPipeline::addChunkCreationTask(const ChunkTask& task) {
    attributeGenerationQueue.push_back(task);
    processingChunks.insert(task.gridCoords);
    if (isLoading) {
        totalChunksLoading++;
    }
}

void ChunkGenerationPipeline::processAttributeGenerationQueue() {
    int currentChunkIteration = 0;
    while (!attributeGenerationQueue.empty() && currentChunkIteration < maxChunksPerIteration) {
        ChunkTask task = attributeGenerationQueue.front();
        attributeGenerationQueue.pop_front();

        attributeGenerationFutures.emplace_back(std::async(std::launch::async, [this, task]() {
            return loadChunkAtPosition(glm::ivec2(task.gridCoords.x, task.gridCoords.y));
        }));
        currentChunkIteration++;
    }
}

void ChunkGenerationPipeline::runPostProcessing() {
    for (auto& chunk : chunkGrid) {
        terrainMeshGenerator->calculateSmoothNormals(chunk.second->getTerrainTriangles());
    }
}

void ChunkGenerationPipeline::completeAttributeGenerationQueue() {
    currentChunkIteration = 0;

    for (auto it = attributeGenerationFutures.begin(); it != attributeGenerationFutures.end();) {
        if (currentChunkIteration == maxChunksPerIteration) return;

        if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            Chunk* chunk = it->get();
            if (chunk->attributeGenerationCompleted) {
                chunk->generateTerrain(terrainMeshGenerator);
                chunkGrid[chunk->gridCoords] = chunk;
                sendTerrainToRenderer(chunk);
                if (!isAlreadySerialized) terrainSerializer.serialize(chunk->getTerrain());
            }
            it = attributeGenerationFutures.erase(it);
            processingChunks.erase(chunk->gridCoords);

            if (isLoading) {
                totalChunksLoaded++;
                if (totalChunksLoaded == totalChunksLoading) {
                    runPostProcessing();
                    isLoading = false;
                    isLoaded = true;
                }
            }

            currentChunkIteration++;
        } else {
            ++it;
        }
    }
}

Chunk* ChunkGenerationPipeline::loadChunkAtPosition(const glm::ivec2& gridCoords) {
    int minX = gridCoords.x * gridSize;
    int maxX = minX + gridSize;
    int minZ = gridCoords.y * gridSize;
    int maxZ = minZ + gridSize;

    updateWorldBounds(minX, minZ, maxX, maxZ);

    TerrainMeshData meshData =
        terrainMeshGenerator->generateMeshData(gridSize, minX, maxX, minZ, maxZ);
    TerrainGrid* terrainGrid =
        new TerrainGrid(gridSize, glm::vec2(minX, minZ), glm::vec2(maxX, maxZ), meshData.triangles);
    Chunk* newChunk = new Chunk(meshData, terrainGrid, gridCoords);

    return newChunk;
}

Chunk* ChunkGenerationPipeline::loadChunkFromBinary() {
    Terrain* terrain =
        terrainSerializer.deserializeNext();  // returns null if there's no more chunks to process

    if (terrain == nullptr) return nullptr;

    return new Chunk(terrain);
}

bool ChunkGenerationPipeline::chunkExists(const glm::ivec2& gridCoords) const {
    return chunkGrid.find(gridCoords) != chunkGrid.end() || processingChunks.contains(gridCoords);
}

void ChunkGenerationPipeline::sendTerrainToRenderer(Chunk* chunk) {
    Display.getBatchRenderer().addModelToBatch("terrain", chunk->terrain);
    chunk->addedToRenderer = true;
}

void ChunkGenerationPipeline::updateWorldBounds(float chunkMinX, float chunkMinZ, float chunkMaxX,
                                                float chunkMaxZ) {
    if (chunkMinX < worldMin.x) worldMin.x = chunkMinX;
    if (chunkMinZ < worldMin.y) worldMin.y = chunkMinZ;

    if (chunkMaxX > worldMax.x) worldMax.x = chunkMaxX;
    if (chunkMaxZ > worldMax.y) worldMax.y = chunkMaxZ;
}

float ChunkGenerationPipeline::getGlobalMinHeight() const {
    return terrainMeshGenerator->globalMinHeight;
}

float ChunkGenerationPipeline::getGlobalMaxHeight() const {
    return terrainMeshGenerator->globalMaxHeight;
}
