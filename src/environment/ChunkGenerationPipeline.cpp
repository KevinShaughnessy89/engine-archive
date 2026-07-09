#include "ChunkGenerationPipeline.hpp"

#include <algorithm>
#include <memory>

#include "TerrainMeshGenerator.hpp"
#include "TerrainMeshGeneratorStructs.hpp"
#include "components/rendering/InstancedRenderable.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "rendering/InstancedModel.hpp"
#include "rendering/ModelLoader.hpp"
#include "rendering/Texture.hpp"
#include "rendering/TextureManager.hpp"

ChunkGenerationPipeline::ChunkGenerationPipeline(
    std::unordered_map<glm::ivec2, std::unique_ptr<CollisionShapeGrid>, PairHash_1>&
        chunkCollisionGrid,
    ChunkModel& chunkModel, int maxChunksPerIteration)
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

void ChunkGenerationPipeline::createChunk(TerrainMeshData& meshData) {
    std::vector<uint32_t> triangles;
    for (const auto& triangle : meshData.triangles) {
        triangles.push_back(triangle.buildEntity(Triangles));
    }

    std::vector<glm::vec3> vertices;
    for (const auto& vertex : meshData.meshVertices) {
        vertices.push_back(vertex.position);
    }

    chunkModel.loadChunk(vertices, glm::vec3(meshData.minX, meshData.minHeight, meshData.minZ),
                         glm::vec3(meshData.maxX, meshData.maxHeight, meshData.maxZ));

    chunkCollisionGrid[meshData.gridCoords] =
        std::make_unique<CollisionShapeGrid>(glm::vec2(meshData.minX, meshData.minZ),
                                             glm::vec2(meshData.maxX, meshData.maxZ), triangles);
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
    float vertexSpacing =
        static_cast<float>(TerrainConfig::gridSize) / TerrainConfig::triangleCount;
    int worldResolution = static_cast<int>(
        std::round((EnvironmentState::worldMax.x - EnvironmentState::worldMin.x) / vertexSpacing));

    std::vector<float> heightMap = terrainMeshGenerator->generateWorldHeightMap(
        worldResolution, EnvironmentState::worldMin.x, EnvironmentState::worldMin.y,
        EnvironmentState::worldMax.x, EnvironmentState::worldMax.y);

    std::vector<GLuint> generatedTextures = terrainMeshGenerator->generateHeightMapTextures(
        heightMap, EnvironmentState::globalMinHeight, EnvironmentState::globalMaxHeight,
        EnvironmentState::worldMin.x, EnvironmentState::worldMin.y, EnvironmentState::worldMax.x,
        EnvironmentState::worldMax.y, worldResolution);

    Texture* normalMap = new Texture2D(generatedTextures[0], "generatedNormalMap", "2D", "");
    Texture* tangentMap = new Texture2D(generatedTextures[1], "generatedTangentMap", "2D", "");
    Texture* bitangentMap = new Texture2D(generatedTextures[2], "generatedBitangentMap", "2D", "");

    Texture* detailNormal = Textures.getTexture("normal_detail");
    detailNormal->setUniform("normalDetail");
    Texture* terrainAlbedo = Textures.getTexture("terrain_albedo");
    terrainAlbedo->setUniform("terrain_albedo");

    Texture* rockyDetailNormal = Textures.getTexture("normal_rocky_detail");
    rockyDetailNormal->setUniform("rockyNormalDetail");

    Texture* rockyAlbedo = Textures.getTexture("rocky_albedo");
    rockyAlbedo->setUniform("rocky_albedo");

    chunkModel.textures = {normalMap,     tangentMap,        bitangentMap, detailNormal,
                           terrainAlbedo, rockyDetailNormal, rockyAlbedo};

    terrainAssetFactory.generateTreePlacements();

    InstancedModel* pineModel = nullptr;
    if (!ModelRegistry.entities["trees"].empty()) {
        pineModel = Registry.get<InstancedRenderable>(ModelRegistry.entities["trees"].front()).model;
    }
    InstancedModel* birchModel = nullptr;
    if (!ModelRegistry.entities["tree_7"].empty()) {
        birchModel =
            Registry.get<InstancedRenderable>(ModelRegistry.entities["tree_7"].front()).model;
    }

    for (auto& treeData : terrainAssetFactory.trees) {
        if (treeData.type == TreeType::Pine && pineModel) {
            pineModel->allInstances.insert(pineModel->allInstances.end(), treeData.trees.begin(),
                                           treeData.trees.end());
        } else if (treeData.type == TreeType::Birch && birchModel) {
            birchModel->allInstances.insert(birchModel->allInstances.end(), treeData.trees.begin(),
                                            treeData.trees.end());
        }
    }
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
            createChunk(meshData);
            if (!terrainSerializer.fileExists(meshData.gridCoords)) {
                terrainSerializer.serialize(meshData);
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
    TerrainMeshData meshData = terrainSerializer.deserialize(gridCoords);

    updateWorldBounds(meshData.minX, meshData.minZ, meshData.maxX, meshData.maxZ);

    return meshData;
}

bool ChunkGenerationPipeline::chunkExists(const glm::ivec2& gridCoords) const {
    return chunkCollisionGrid.find(gridCoords) != chunkCollisionGrid.end() ||
           processingChunks.contains(gridCoords);
}

void ChunkGenerationPipeline::updateWorldBounds(float chunkMinX, float chunkMinZ, float chunkMaxX,
                                                float chunkMaxZ) {
    if (chunkMinX < EnvironmentState::worldMin.x) EnvironmentState::worldMin.x = chunkMinX;
    if (chunkMinZ < EnvironmentState::worldMin.y) EnvironmentState::worldMin.y = chunkMinZ;

    if (chunkMaxX > EnvironmentState::worldMax.x) EnvironmentState::worldMax.x = chunkMaxX;
    if (chunkMaxZ > EnvironmentState::worldMax.y) EnvironmentState::worldMax.y = chunkMaxZ;
}