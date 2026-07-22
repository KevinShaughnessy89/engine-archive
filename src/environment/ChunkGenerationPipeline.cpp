#include "ChunkGenerationPipeline.hpp"

#include <chrono>
#include <glm/ext/vector_int2.hpp>
#include <memory>
#include <thread>
#include <tracy/Tracy.hpp>

#include "HeightMapGenerator.hpp"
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
      isLoading(false),
      totalChunksLoaded(0),
      totalChunksLoading(0),
      maxChunksPerIteration(maxChunksPerIteration),
      currentChunkIteration(0) {
    ZoneScoped;
    TerrainMeshGenerator::init();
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

    glm::vec3 aabbMin(meshData.minX, meshData.minHeight, meshData.minZ);
    glm::vec3 aabbMax(meshData.maxX, meshData.maxHeight, meshData.maxZ);

    if (meshData.buildCollision) {
        triangleGenerationTasks[meshData.gridCoords] =
            TriangleTask(meshData.gridCoords, meshData.triangles);

        chunkModel.loadChunk(meshData.meshVertices_lod0, aabbMin, aabbMax, 0);
        chunkModel.loadChunk(meshData.meshVertices_lod1, aabbMin, aabbMax, 1);
        chunkModel.loadChunk(meshData.meshVertices_lod2, aabbMin, aabbMax, 2);

        chunkCollisionGrid[meshData.gridCoords] = std::make_unique<CollisionShapeGrid>(
            glm::vec2(meshData.minX, meshData.minZ), glm::vec2(meshData.maxX, meshData.maxZ),
            static_cast<int>(meshData.triangles.size()));
    } else {
        // Render-only chunk: LOD2 mesh only, flagged to draw at any LOD distance until promoted.
        chunkModel.loadChunk(meshData.meshVertices_lod2, aabbMin, aabbMax, 2, true);
    }

    auto afterLoadChunk = clock::now();

    loadedChunks.insert(meshData.gridCoords);

    // NOTE: heightMaps must stay identical to the mesh vertices -- collision promotion rebuilds
    // meshes/triangles from this map, so no further filtering may be applied past this point.
    chunkModel.heightMaps[meshData.gridCoords] = std::move(meshData.heightMap2D);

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
    if (attributeGenerationQueue.empty()) return;

    CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);
    glm::ivec2 center = GridHelper::worldToChunkIndex(cameraState.cameraPosition);
    auto chebyshev = [&](const glm::ivec2& coords) {
        return std::max(std::abs(coords.x - center.x), std::abs(coords.y - center.y));
    };

    // Purge queued (never dispatched) tasks the camera has left behind; in-flight futures can't
    // be cancelled, but the concurrency cap below keeps almost everything in this queue instead.
    for (auto it = attributeGenerationQueue.begin(); it != attributeGenerationQueue.end();) {
        if (chebyshev(it->gridCoords) > TerrainConfig::renderRadius + 1) {
            processingChunks.erase(it->gridCoords);
            if (isLoading) totalChunksLoading--;
            it = attributeGenerationQueue.erase(it);
        } else {
            ++it;
        }
    }

    // Nearest-first: the chunk you're about to reach always builds before the horizon does.
    std::sort(attributeGenerationQueue.begin(), attributeGenerationQueue.end(),
              [&](const ChunkTask& a, const ChunkTask& b) {
                  return chebyshev(a.gridCoords) < chebyshev(b.gridCoords);
              });

    // Fill workers only up to the core count so the backlog stays reorderable/discardable here
    // rather than being buried in uncancellable std::async futures.
    size_t maxInFlight = std::max(4u, std::thread::hardware_concurrency());
    while (!attributeGenerationQueue.empty() && attributeGenerationFutures.size() < maxInFlight) {
        ChunkTask task = attributeGenerationQueue.front();
        attributeGenerationQueue.pop_front();

        attributeGenerationFutures.emplace_back(std::async(std::launch::async, [this, task] {
            return loadChunkAtPosition(task.gridCoords, task.buildCollision);
        }));
    }
}

void ChunkGenerationPipeline::runPostProcessing() {
    ZoneScoped;
    float vertexSpacing =
        static_cast<float>(TerrainConfig::gridSize) / TerrainConfig::triangleCount;
    int worldResolution = static_cast<int>(
        std::round((EnvironmentState::worldMax.x - EnvironmentState::worldMin.x) / vertexSpacing));
    // The render window now spans the whole visible world; three RGBA32F maps at vertex spacing
    // would be hundreds of MB, so cap resolution and accept coarser texels for far shading.
    worldResolution = std::min(worldResolution, 1024);

    std::vector<float> heightMap = TerrainMeshGenerator::generateWorldHeightMap(
        worldResolution, EnvironmentState::worldMin.x, EnvironmentState::worldMin.y,
        EnvironmentState::worldMax.x, EnvironmentState::worldMax.y);

    std::vector<GLuint> generatedTextures = TerrainMeshGenerator::generateHeightMapTextures(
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

    CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);
    glm::ivec2 center = GridHelper::worldToChunkIndex(cameraState.cameraPosition);

    for (auto it = attributeGenerationFutures.begin(); it != attributeGenerationFutures.end();) {
        if (currentChunkIteration == maxChunksPerIteration) return;
        TerrainMeshData meshData;
        if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            meshData = it->get();
            // Stale completion: the camera moved on while this generated. Drop it instead of
            // uploading a chunk destructGrids would immediately tear back down. During the
            // initial load the camera is static, and skipping would stall the loaded==loading
            // completion gate, so everything counts there.
            int chebyshev = std::max(std::abs(meshData.gridCoords.x - center.x),
                                     std::abs(meshData.gridCoords.y - center.y));
            if (!isLoading && chebyshev > TerrainConfig::renderRadius + 1) {
                processingChunks.erase(meshData.gridCoords);
                it = attributeGenerationFutures.erase(it);
                continue;
            }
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

TerrainMeshData ChunkGenerationPipeline::loadChunkAtPosition(const glm::ivec2& gridCoords,
                                                             bool buildCollision) {
    ZoneScoped;
    int minX = gridCoords.x * TerrainConfig::gridSize;
    int maxX = minX + TerrainConfig::gridSize;
    int minZ = gridCoords.y * TerrainConfig::gridSize;
    int maxZ = minZ + TerrainConfig::gridSize;

    updateWorldBounds(minX, minZ, maxX, maxZ);

    using clock = std::chrono::steady_clock;
    auto stepStart = clock::now();

    TerrainMeshData meshData = TerrainMeshGenerator::generateMeshData(
        TerrainConfig::gridSize, minX, maxX, minZ, maxZ, gridCoords, buildCollision);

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