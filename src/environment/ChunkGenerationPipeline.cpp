#include "ChunkGenerationPipeline.hpp"

#include <memory>

#include "ChunkBuilder.hpp"
#include "StaticGeometrySource.hpp"
#include "TerrainMeshGenerator.hpp"
#include "TerrainMeshGeneratorStructs.hpp"
#include "components/rendering/Renderable.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "rendering/DisplayManager.hpp"

ChunkGenerationPipeline::ChunkGenerationPipeline(
    std::unordered_map<glm::ivec2, std::unique_ptr<StaticGeometrySource>, PairHash_1>& chunkGrid,
    int maxChunksPerIteration)
    : chunkGrid(chunkGrid),
      terrainSerializer(terrainSerializer),
      terrainMeshGenerator(terrainMeshGenerator),
      isLoading(false),
      totalChunksLoaded(0),
      totalChunksLoading(0),
      maxChunksPerIteration(maxChunksPerIteration),
      currentChunkIteration(0) {
    terrainMeshGenerator = new TerrainMeshGenerator();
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

        // if (isLoading && terrainSerializer.fileDataExists) {
        //     attributeGenerationFutures.emplace_back(std::async(
        //         std::launch::async, [this, task] { return loadChunkFromBinary(task.gridCoords);
        //         }));
        // } else {
        attributeGenerationFutures.emplace_back(std::async(
            std::launch::async, [this, task] { return loadChunkAtPosition(task.gridCoords); }));
        //  }

        currentChunkIteration++;
    }
}

void ChunkGenerationPipeline::runPostProcessing() {
    for (auto& chunk : chunkGrid) {
        terrainMeshGenerator->calculateSmoothNormals(chunk.second->collisionGrid.getGridObjects());
    }
}

void createChunkEntity(StaticGeometrySource* chunk) {
    entt::entity e = Registry.create();
    Registry.emplace<Renderable>(e, chunk->getModel(), Display.getTerrainShaderID(),
                                 RenderLayer::Terrain, true);
}

void ChunkGenerationPipeline::completeAttributeGenerationQueue() {
    currentChunkIteration = 0;

    for (auto it = attributeGenerationFutures.begin(); it != attributeGenerationFutures.end();) {
        if (currentChunkIteration == maxChunksPerIteration) return;
        TerrainMeshData meshData;
        if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            meshData = it->get();
            std::unique_ptr<StaticGeometrySource> chunk =
                ChunkBuilder::generateTerrain(terrainMeshGenerator, meshData);
            if (!chunk) {
                std::cout << "not chunk" << std::endl;
            }
            createChunkEntity(chunk.get());
            chunkGrid[meshData.gridCoords] = std::move(chunk);
            if (!terrainSerializer.fileDataExists) {
                terrainSerializer.serialize(chunk.get());
            }
            it = attributeGenerationFutures.erase(it);
            processingChunks.erase(meshData.gridCoords);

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

TerrainMeshData ChunkGenerationPipeline::loadChunkAtPosition(const glm::ivec2& gridCoords) {
    int minX = gridCoords.x * TerrainConfig::gridSize;
    int maxX = minX + TerrainConfig::gridSize;
    int minZ = gridCoords.y * TerrainConfig::gridSize;
    int maxZ = minZ + TerrainConfig::gridSize;

    updateWorldBounds(minX, minZ, maxX, maxZ);

    return terrainMeshGenerator->generateMeshData(TerrainConfig::gridSize, minX, maxX, minZ, maxZ,
                                                  gridCoords);
}

TerrainMeshData ChunkGenerationPipeline::loadChunkFromBinary(const glm::ivec2& gridCoords) {
    int minX = gridCoords.x * TerrainConfig::gridSize;
    int maxX = minX + TerrainConfig::gridSize;
    int minZ = gridCoords.y * TerrainConfig::gridSize;
    int maxZ = minZ + TerrainConfig::gridSize;

    std::vector<glm::vec3> vertices = terrainSerializer.deserializeMeshVertices(gridCoords);

    updateWorldBounds(minX, minZ, maxX, maxZ);

    return terrainMeshGenerator->calculateMeshData(vertices, minX, minZ, maxX, maxZ, gridCoords);
}

bool ChunkGenerationPipeline::chunkExists(const glm::ivec2& gridCoords) const {
    return chunkGrid.find(gridCoords) != chunkGrid.end() || processingChunks.contains(gridCoords);
}

void ChunkGenerationPipeline::updateWorldBounds(float chunkMinX, float chunkMinZ, float chunkMaxX,
                                                float chunkMaxZ) {
    if (chunkMinX < EnvironmentState::worldMin.x) EnvironmentState::worldMin.x = chunkMinX;
    if (chunkMinZ < EnvironmentState::worldMin.y) EnvironmentState::worldMin.y = chunkMinZ;

    if (chunkMaxX > EnvironmentState::worldMax.x) EnvironmentState::worldMax.x = chunkMaxX;
    if (chunkMaxZ > EnvironmentState::worldMax.y) EnvironmentState::worldMax.y = chunkMaxZ;
}
