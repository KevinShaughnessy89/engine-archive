#include "ChunkGenerationPipeline.hpp"

#include <memory>

#include "Chunk.hpp"
#include "TerrainMeshGenerator.hpp"
#include "TerrainMeshGeneratorStructs.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "rendering/TextureManager.hpp"

ChunkGenerationPipeline::ChunkGenerationPipeline(
    std::unordered_map<glm::ivec2, CollisionShapeGrid, PairHash_1>& chunkCollisionGrid,
    ChunkModel* chunkModel, int maxChunksPerIteration)
    : chunkCollisionGrid(chunkCollisionGrid),
      chunkModel(chunkModel),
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

std::unique_ptr<Chunk> ChunkGenerationPipeline::createChunk(TerrainMeshData& meshData) {
    auto& vertices = meshData.meshVertices;
    int startIndex = chunkVertices.size();
    int endIndex = startIndex + vertices.size();

    std::vector<uint32_t> triangles;
    for (const auto& triangle : meshData.triangles) {
        triangles.push_back(triangle.buildEntity(Triangles));
    }

    for (int i = startIndex; i < endIndex; i++) {
        chunkVertices[i] = vertices[i - startIndex].position;
    }

    return std::make_unique<Chunk>(triangles, startIndex, endIndex, meshData.minX, meshData.maxX,
                                   meshData.minZ, meshData.maxZ, meshData.minHeight,
                                   meshData.maxHeight);
}

void ChunkGenerationPipeline::processAttributeGenerationQueue() {
    int currentChunkIteration = 0;
    while (!attributeGenerationQueue.empty() && currentChunkIteration < maxChunksPerIteration) {
        ChunkTask task = attributeGenerationQueue.front();
        attributeGenerationQueue.pop_front();

        if (isLoading && terrainSerializer.fileExists(task.gridCoords)) {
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
    // nothing to do for now
}

// void createChunkEntity(StaticTriangleSource* chunk) {
//     entt::entity e = Registry.create();
//     Registry.emplace<Renderable>(e, chunk->getModel(), Display.getTerrainShaderID(),
//                                  RenderLayer::Terrain, true);
// }

void ChunkGenerationPipeline::completeAttributeGenerationQueue() {
    currentChunkIteration = 0;

    for (auto it = attributeGenerationFutures.begin(); it != attributeGenerationFutures.end();) {
        if (currentChunkIteration == maxChunksPerIteration) return;
        TerrainMeshData meshData;
        if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            meshData = it->get();
            std::unique_ptr<Chunk> chunk = createChunk(meshData);
            if (!terrainSerializer.fileExists(meshData.gridCoords)) {
                terrainSerializer.serialize(meshData);
            }
            chunkGrid[meshData.gridCoords] = std::move(chunk);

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
    TerrainMeshData meshData = terrainSerializer.deserialize(gridCoords);

    updateWorldBounds(meshData.minX, meshData.minZ, meshData.maxX, meshData.maxZ);

    Texture* detailNormal = Textures.getTextureAs("normalDetail", "normalDetail");
    detailNormal->setUniform("normalDetail");
    Texture* terrainAlbedo = Textures.getTextureAs("terrain_albedo", "terrain_albedo");
    terrainAlbedo->setUniform("terrain_albedo");
    meshData.textures = {detailNormal, terrainAlbedo};

    return meshData;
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