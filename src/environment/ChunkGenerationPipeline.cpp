#include "ChunkGenerationPipeline.hpp"

#include <chrono>
#include <glm/ext/vector_int2.hpp>
#include <memory>
#include <tracy/Tracy.hpp>

#include "TerrainMeshGenerator.hpp"
#include "TerrainMeshGeneratorStructs.hpp"
#include "components/rendering/CameraState.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/GridHelper.hpp"
#include "rendering/CameraController.hpp"
#include "rendering/DebugState.hpp"
#include "rendering/InstancedModel.hpp"
#include "rendering/Texture.hpp"
#include "rendering/TextureManager.hpp"

ChunkGenerationPipeline::ChunkGenerationPipeline(
    std::unordered_map<glm::ivec2, std::unique_ptr<CollisionShapeGrid>, PairHash_1>&
        chunkCollisionGrid,
    std::unordered_set<glm::ivec2, PairHash_1>& loadedChunks, ChunkModel& chunkModel,
    int maxChunksPerIteration)
    : chunkCollisionGrid(chunkCollisionGrid),
      loadedChunks(loadedChunks),
      chunkModel(chunkModel),
      terrainMeshGenerator(terrainMeshGenerator),
      isLoading(false),
      totalChunksLoaded(0),
      totalChunksLoading(0),
      maxChunksPerIteration(maxChunksPerIteration),
      currentChunkIteration(0) {
    ZoneScoped;
    terrainMeshGenerator = new TerrainMeshGenerator();
}

ChunkGenerationPipeline::~ChunkGenerationPipeline() = default;

void ChunkGenerationPipeline::runIfNeeded() {
    ZoneScoped;
    if (attributeGenerationQueue.empty() && attributeGenerationFutures.empty()) return;

    using clock = std::chrono::steady_clock;
    auto toMs = [](clock::duration d) {
        return std::chrono::duration<double, std::milli>(d).count();
    };

    auto stepStart = clock::now();

    processAttributeGenerationQueue();

    auto afterProcessQueue = clock::now();

    completeAttributeGenerationQueue();

    auto afterCompleteQueue = clock::now();

    CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);
    glm::ivec2 gridCoords = GridHelper::worldToChunkIndex(cameraState.cameraPosition);

    auto afterCameraLookup = clock::now();

    // Don't throttle triangle generation during the initial load - only once the world is fully
    // loaded and streaming is happening behind gameplay do we need to stay off the main thread's
    // budget.
    auto triangleBudgetDeadline =
        isLoaded ? afterCameraLookup + std::chrono::microseconds(2500) : clock::time_point::max();

    for (auto it = triangleGenerationTasks.begin();
         it != triangleGenerationTasks.end() && clock::now() < triangleBudgetDeadline;) {
        TriangleTask& task = it->second;
        glm::ivec2 gridCoord = task.gridCoords;
        completeTriangleTasks(gridCoord, task, triangleBudgetDeadline);
        if (task.isGenerated) {
            auto triangleIDs = std::move(task.triangleIDs);
            it = triangleGenerationTasks.erase(it);
            for (auto& triangle : triangleIDs) {
                chunkCollisionGrid[gridCoord]->insertObject(triangle);
            }
        } else
            it++;
    }

    auto afterTriangleTasks = clock::now();

    // std::cout << "[PROFILE] runIfNeeded "
    //           << "processQueue=" << toMs(afterProcessQueue - stepStart) << "ms "
    //           << "completeQueue=" << toMs(afterCompleteQueue - afterProcessQueue) << "ms "
    //           << "cameraLookup=" << toMs(afterCameraLookup - afterCompleteQueue) << "ms "
    //           << "triangleTasks=" << toMs(afterTriangleTasks - afterCameraLookup) << "ms "
    //           << "total=" << toMs(afterTriangleTasks - stepStart) << "ms" << std::endl;
}

void ChunkGenerationPipeline::addChunkCreationTask(const ChunkTask& task) {
    ZoneScoped;
    attributeGenerationQueue.push_back(task);
    processingChunks.insert(task.gridCoords);

    if (isLoading) {
        totalChunksLoading++;
    }
}

void ChunkGenerationPipeline::completeTriangleTasks(
    glm::ivec2 gridCoords, TriangleTask& task, std::chrono::steady_clock::time_point deadline) {
    ZoneScoped;
    if (task.chunkSlot == std::numeric_limits<uint32_t>::max()) {
        task.chunkSlot = Triangles.allocateChunk(gridCoords);
    }

    for (int i = task.completedTriangles; i < task.totalTriangles; i++) {
        if (std::chrono::steady_clock::now() >= deadline) {
            return;
        }
        auto triangleID = task.triangles[i].buildEntity(Triangles, size_t(task.chunkSlot));
        task.triangleIDs.push_back(triangleID);
        task.completedTriangles++;
    }

    task.isGenerated = true;
}

void ChunkGenerationPipeline::createChunk(TerrainMeshData& meshData) {
    ZoneScoped;
    using clock = std::chrono::steady_clock;
    auto toMs = [](clock::duration d) {
        return std::chrono::duration<double, std::milli>(d).count();
    };

    auto stepStart = clock::now();

    triangleGenerationTasks[meshData.gridCoords] =
        TriangleTask(meshData.gridCoords, meshData.triangles);

    auto afterTriangles = clock::now();

    for (int lod = 0; lod < 3; lod++) {
        if (lod == 0) {
            chunkModel.loadChunk(meshData.meshVertices_lod0,
                                 glm::vec3(meshData.minX, meshData.minHeight, meshData.minZ),
                                 glm::vec3(meshData.maxX, meshData.maxHeight, meshData.maxZ), lod);
        }
        if (lod == 1) {
            chunkModel.loadChunk(meshData.meshVertices_lod1,
                                 glm::vec3(meshData.minX, meshData.minHeight, meshData.minZ),
                                 glm::vec3(meshData.maxX, meshData.maxHeight, meshData.maxZ), lod);
        }
        if (lod == 2) {
            chunkModel.loadChunk(meshData.meshVertices_lod2,
                                 glm::vec3(meshData.minX, meshData.minHeight, meshData.minZ),
                                 glm::vec3(meshData.maxX, meshData.maxHeight, meshData.maxZ), lod);
        }
    }

    auto afterLoadChunk = clock::now();

    loadedChunks.insert(meshData.gridCoords);

    chunkCollisionGrid[meshData.gridCoords] = std::make_unique<CollisionShapeGrid>(
        glm::vec2(meshData.minX, meshData.minZ), glm::vec2(meshData.maxX, meshData.maxZ),
        static_cast<int>(meshData.triangles.size()));

    // auto afterCollisionGrid = clock::now();

    // std::cout << "[PROFILE] createChunk (" << meshData.gridCoords.x << ", " <<
    // meshData.gridCoords.y
    //           << ") "
    //           << "buildTriangles=" << toMs(afterTriangles - stepStart) << "ms "
    //           << "loadChunk=" << toMs(afterLoadChunk - afterTriangles) << "ms "
    //           << "collisionGrid=" << toMs(afterCollisionGrid - afterLoadChunk) << "ms "
    //           << "total=" << toMs(afterCollisionGrid - stepStart) << "ms" << std::endl;
}

void ChunkGenerationPipeline::processAttributeGenerationQueue() {
    ZoneScoped;
    int currentChunkIteration = 0;
    while (!attributeGenerationQueue.empty() && currentChunkIteration < maxChunksPerIteration) {
        ChunkTask task = attributeGenerationQueue.front();
        attributeGenerationQueue.pop_front();

        attributeGenerationFutures.emplace_back(std::async(
            std::launch::async, [this, task] { return loadChunkAtPosition(task.gridCoords); }));

        currentChunkIteration++;
    }
}

void ChunkGenerationPipeline::runPostProcessing() {
    ZoneScoped;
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

    Texture* detailNormal = Textures.getTexture("data_terrain_normal");
    detailNormal->setUniform("textureNormal");
    Texture* terrainAlbedo = Textures.getTexture("terrain_diffuse");
    terrainAlbedo->setUniform("textureDiffuse");
    Texture* roughnessMap = Textures.getTexture("data_terrain_roughness");
    roughnessMap->setUniform("textureRoughness");
    Texture* occlusionMap = Textures.getTexture("data_terrain_ao");
    occlusionMap->setUniform("textureAO");
    Texture* displacementMap = Textures.getTexture("data_terrain_displacement");
    displacementMap->setUniform("textureDisplacement");

    chunkModel.textures = {normalMap,     tangentMap,   bitangentMap, detailNormal,
                           terrainAlbedo, roughnessMap, occlusionMap, displacementMap};

    if (DebugState::shouldGenerateFoliage) {
        terrainAssetFactory.generateTreePlacements(chunkCollisionGrid);
    }
}

void ChunkGenerationPipeline::completeAttributeGenerationQueue() {
    ZoneScoped;
    ZoneValue(attributeGenerationFutures.size());
    currentChunkIteration = 0;

    for (auto it = attributeGenerationFutures.begin(); it != attributeGenerationFutures.end();) {
        if (currentChunkIteration == maxChunksPerIteration) return;
        TerrainMeshData meshData;
        if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            meshData = it->get();
            createChunk(meshData);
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
    ZoneValue(currentChunkIteration);
}

TerrainMeshData ChunkGenerationPipeline::loadChunkAtPosition(const glm::ivec2& gridCoords) {
    ZoneScoped;
    int minX = gridCoords.x * TerrainConfig::gridSize;
    int maxX = minX + TerrainConfig::gridSize;
    int minZ = gridCoords.y * TerrainConfig::gridSize;
    int maxZ = minZ + TerrainConfig::gridSize;

    updateWorldBounds(minX, minZ, maxX, maxZ);

    using clock = std::chrono::steady_clock;
    auto stepStart = clock::now();

    TerrainMeshData meshData = terrainMeshGenerator->generateMeshData(TerrainConfig::gridSize, minX,
                                                                      maxX, minZ, maxZ, gridCoords);

    // auto afterGenerate = clock::now();
    // std::cout << "[PROFILE] vertexGeneration (" << gridCoords.x << ", " << gridCoords.y << ") "
    //           << std::chrono::duration<double, std::milli>(afterGenerate - stepStart).count()
    //           << "ms" << std::endl;

    return meshData;
}

bool ChunkGenerationPipeline::chunkExists(const glm::ivec2& gridCoords) const {
    ZoneScoped;
    for (const auto& slot : chunkModel.slots) {
        if ((slot.active && slot.aabbMin.x <= gridCoords.x * TerrainConfig::gridSize &&
             slot.aabbMax.x >= gridCoords.x * TerrainConfig::gridSize &&
             slot.aabbMin.z <= gridCoords.y * TerrainConfig::gridSize &&
             slot.aabbMax.z >= gridCoords.y * TerrainConfig::gridSize) ||
            (processingChunks.find(gridCoords) != processingChunks.end())) {
            return true;
        }
    }
    return false;
}

void ChunkGenerationPipeline::updateWorldBounds(float chunkMinX, float chunkMinZ, float chunkMaxX,
                                                float chunkMaxZ) {
    ZoneScoped;
    if (chunkMinX < EnvironmentState::worldMin.x) EnvironmentState::worldMin.x = chunkMinX;
    if (chunkMinZ < EnvironmentState::worldMin.y) EnvironmentState::worldMin.y = chunkMinZ;

    if (chunkMaxX > EnvironmentState::worldMax.x) EnvironmentState::worldMax.x = chunkMaxX;
    if (chunkMaxZ > EnvironmentState::worldMax.y) EnvironmentState::worldMax.y = chunkMaxZ;
}