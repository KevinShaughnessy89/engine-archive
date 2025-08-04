#include "ChunkGenerationPipeline.hpp"

#include "Core.hpp"
#include "TerrainMeshGenerator.hpp"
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
    if (attributeGenerationQueue.empty() && meshWeldingQueue.empty()) return;

    processAttributeGenerationQueue();
    loadMeshWeldingQueue();
    processWeldingQueue();
    completeMeshWeldingQueue();
}

void ChunkGenerationPipeline::addChunkCreationTask(const ChunkTask& task) {
    attributeGenerationQueue.push_back(task);
    processingChunks.insert(task.gridCoords);
}

void ChunkGenerationPipeline::processAttributeGenerationQueue() {
    int currentChunkIteration = 0;
    while (!attributeGenerationQueue.empty() && currentChunkIteration < maxChunksPerIteration) {
        ChunkTask task = attributeGenerationQueue.front();
        taskQueue.pop_front();

        attributeGenerationFutures.emplace_back(std::async(std::launch::async, [this, task]() {
            return loadChunkAtPosition(glm::ivec2(task.gridCoords.x, task.gridCoords.y));
        }));
        currentChunkIteration++;
    }
}

void ChunkGenerationPipeline::loadMeshWeldingQueue() {
    currentChunkIteration = 0;

    for (auto it = attributeGenerationFutures.begin(); it != attributeGenerationFutures.end();) {
        if (currentChunkIteration == maxChunksPerIteration) return;

        if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            Chunk* chunk = it->get();
            if (chunk->attributeGenerationCompleted) {
                meshWeldingQueue.push(chunk);
                meshWeldingGrid[chunk->gridCoords] = chunk;
            }
            it = attributeGenerationFutures.erase(it);

            currentChunkIteration++;
        } else {
            ++it;
        }
    }
}

void ChunkGenerationPipeline::completeMeshWeldingQueue() {
    currentChunkIteration = 0;

    for (auto it = meshWeldingFutures.begin(); it != meshWeldingFutures.end();) {
        if (currentChunkIteration == maxChunksPerIteration) return;

        if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            Chunk* chunk = it->get();
            if (chunk->meshWeldingCompleted) {
                sendTerrainToRenderer(chunk);
            }
            it = meshWeldingFutures.erase(it);
            processChunks.erase(chunk->gridCoords);

            if (isLoading) {
                totalChunksLoaded++;
                std::cout << "loaded:  " << totalChunksLoaded << std::endl;
                if (totalChunksLoaded == totalChunksLoading) {
                    isLoading = false;
                    this->lookUpRadius /= 2;
                }
            }

            currentChunkIteration++;
        } else {
            ++it;
        }
    }
}

void ChunkGenerationPipeline::processWeldingQueue() {
    int currentChunkIteration = 10;

    while (!meshWeldingQueue.empty() && currentIteration < maxChunkPerIteration) {
        Chunk* next = meshWeldingQueue.front();
        meshWeldingQueue.pop_front();

        glm::ivec2 gridCoords = next->gridCoords;

        auto rightIt = chunkGrid.find(glm::ivec2(gridCoords.x + 1, gridCoords.z));
        Chunk* chunkRight = rightIt->second;

        auto bottomIt = chunkGrid.find(glm::ivec2(gridCoords.x, gridCoords.z + 1));
        Chunk* chunkBottom = bottomIt->second;

        if (bottomIt != meshWeldingGrid.end() && !chunkBottom->meshWeldingCompleted) {
            meshWeldingFutures.emplace_back(std::async(std::launch::async, [this, task]() {
                return smoothMeshProcessor.processBottomEdge(next, chunkBottom);
            }));
            chunkBottom->meshWeldingCompleted = true;
        }

        if (rightIt != meshWeldingGrid.end() && !chunkRight->meshWeldingCompleted) {
            meshWeldingFutures.emplace_back(std::async(std::launch::async, [this, task]() {
                return smoothMeshProcessor.processRightEdge(next, chunkRigth);
            }));
            chunkRight->meshWeldingCompleted = true;
        }

        if (!chunkRight->meshWeldingCompleted || !chunkBottom->meshWeldingCompleted) {
            meshWeldingQueue.push_back(next);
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
    if (chunk->attributeGenerationCompleted && chunk->meshWeldingCompleted) {
        Display.getBatchRenderer().addModelToBatch("terrain", chunk->terrain);
        chunk->addedToRenderer = true;
    }
}