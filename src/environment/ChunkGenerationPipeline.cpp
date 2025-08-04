#include "ChunkGenerationPipeline.hpp"

#include "Chunk.hpp"
#include "Terrain.hpp"
#include "TerrainGrid.hpp"
#include "TerrainMeshGenerator.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"

// Forward declarations for external helpers if not included elsewhere.
// If these are in other headers, include those instead.
void sendTerrainToRenderer(Chunk*);  // or include the appropriate header

ChunkGenerationPipeline::ChunkGenerationPipeline(
    std::unordered_map<glm::ivec2, Chunk*, PairHash_1>& chunkGrid, int gridSize,
    int maxChunksPerIteration)
    : chunkGrid(chunkGrid),
      terrainMeshGenerator(terrainMeshGenerator),
      isLoading(false),
      isLoaded(false),
      totalChunksLoaded(0),
      totalChunksLoading(0),
      lookUpRadius(0.0f),
      gridSize(gridSize),
      maxChunksPerIteration(maxChunksPerIteration),
      currentChunkIteration(0) {
    terrainMeshGenerator = new TerrainMeshGenerator(triangleCount, useTriangleStrips);
}

ChunkGenerationPipeline::~ChunkGenerationPipeline() = default;

void ChunkGenerationPipeline::runIfNeeded() {
    if (attributeGenerationQueue.empty() && attributeGenerationFutures.empty()) return;

    processAttributeGenerationQueue();
    processesCompletedChunks();
}

void ChunkGenerationPipeline::addChunkCreationTask(const ChunkTask& task) {
    attributeGenerationQueue.push_back(task);
    processingChunks.insert(task.gridCoords);
    if (isLoading) totalChunksLoading++;
    std::cout << "loaded " << totalChunksLoading << std::endl;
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

void ChunkGenerationPipeline::processesCompletedChunks() {
    currentChunkIteration = 0;

    for (auto it = attributeGenerationFutures.begin(); it != attributeGenerationFutures.end();) {
        if (currentChunkIteration == maxChunksPerIteration) return;

        if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            Chunk* chunk = it->get();
            if (chunk->attributeGenerationCompleted) {
                chunk->generateTerrain(terrainMeshGenerator);
                sendTerrainToRenderer(chunk);
                chunk->addedToRenderer = true;
                it = attributeGenerationFutures.erase(it);
                processingChunks.erase(chunk->gridCoords);
                chunkGrid[chunk->gridCoords] = chunk;
                currentChunkIteration++;
                if (isLoading) totalChunksLoaded++;
                if (totalChunksLoaded == totalChunksLoading) {
                    isLoading = false;
                    isLoaded = true;
                }
            }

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

    TerrainMeshData meshData =
        terrainMeshGenerator->generateMeshData(gridSize, minX, maxX, minZ, maxZ);
    TerrainGrid* terrainGrid =
        new TerrainGrid(gridSize, glm::vec2(minX, minZ), glm::vec2(maxX, maxZ), meshData.triangles);
    Chunk* newChunk = new Chunk(meshData, terrainGrid, gridCoords);

    return newChunk;
}

bool ChunkGenerationPipeline::chunkExists(const glm::ivec2& gridCoords) const {
    return chunkGrid.find(gridCoords) != chunkGrid.end() || processingChunks.contains(gridCoords);
}

void ChunkGenerationPipeline::sendTerrainToRenderer(Chunk* chunk) {
    if (chunk->attributeGenerationCompleted) {
        Display.getBatchRenderer().addModelToBatch("terrain", chunk->terrain);
        chunk->addedToRenderer = true;
    }
}