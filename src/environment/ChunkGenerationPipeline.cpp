#include "core/PrecompiledHeader.hpp"
#include "ChunkGenerationPipeline.hpp"

#include "Chunk.hpp"
#include "HeightMapGenerator.hpp"
#include "Terrain.hpp"
#include "TerrainFileHeader.hpp"
#include "TerrainGrid.hpp"
#include "TerrainMeshGenerator.hpp"
#include "TerrainTriangle.hpp"
#include "core/Config.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"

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
}

ChunkGenerationPipeline::~ChunkGenerationPipeline() = default;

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

        if (isLoading && terrainSerializer.fileDataExists) {
            attributeGenerationFutures.emplace_back(std::async(
                std::launch::async, [this, task] { return loadChunkFromBinary(task.gridCoords); }));
        } else {
            attributeGenerationFutures.emplace_back(std::async(
                std::launch::async, [this, task] { return loadChunkAtPosition(task.gridCoords); }));
        }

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
                if (!chunk->terrainGenerated) chunk->generateTerrain(terrainMeshGenerator);
                chunkGrid[chunk->gridCoords] = chunk;
                sendTerrainToRenderer(chunk);
                if (!terrainSerializer.fileDataExists) {
                    terrainSerializer.serialize(chunk->getTerrain());
                }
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

Chunk* ChunkGenerationPipeline::loadChunkFromBinary(const glm::ivec2& gridCoords) {
    Terrain* terrain = terrainSerializer.deserialize(gridCoords);

    if (terrain == nullptr) return nullptr;

    Chunk* chunk = new Chunk(terrain);

    chunk->meshData.currentSeed = chunk->terrain->currentSeed;

    terrainMeshGenerator->generateHeightMap(chunk->meshData, chunk->minX, chunk->minZ, chunk->maxX,
                                            chunk->maxZ);

    std::vector<GLuint> textures = terrainMeshGenerator->generateHeightMapTexture(
        chunk->meshData.normalHeightMap, chunk->meshData.minHeight, chunk->meshData.maxHeight,
        chunk->minX, chunk->minZ, chunk->maxX, chunk->maxZ);

    Texture* normalMap = new Texture2D(textures[0], "generatedNormalMap", "2D", "");
    Texture* tangentMap = new Texture2D(textures[1], "generatedTangentMap", "2D", "");
    Texture* bitangentMap = new Texture2D(textures[2], "generatedBitangentMap", "2D", "");

    chunk->meshData.textures.push_back(normalMap);
    chunk->meshData.textures.push_back(tangentMap);
    chunk->meshData.textures.push_back(bitangentMap);

    return chunk;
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
