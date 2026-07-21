#include "ChunkManager.hpp"

#include <tracy/Tracy.hpp>

#include "components/rendering/CameraState.hpp"
#include "components/rendering/ChunkRenderable.hpp"
#include "core/Core.hpp"
#include "core/Game.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/EnvironmentState.hpp"
#include "environment/TriangleManager.hpp"
#include "rendering/CameraController.hpp"
#include "rendering/DisplayManager.hpp"


uint32_t ChunkManager::hash(uint32_t x) {
    x ^= x >> 16;
    x *= 0x85ebca6b;
    x ^= x >> 13;
    x *= 0xc2b2ae35;
    x ^= x >> 16;
    return x ^ 0x7fffffff;
}

void ChunkManager::init() {
    // destructGrids() measures against 2 * lookUpRadius (see TerrainConfig::lookUpRadius'
    // comment), so capacity has to cover that same worst-case (2 * (2 * lookUpRadius))^2 window
    // - otherwise a chunk destructGrids is still willing to keep loaded could find
    // chunkModel/Triangles out of slots.
    int maxLoadedChunks = (4 * TerrainConfig::lookUpRadius) * (4 * TerrainConfig::lookUpRadius);
    chunkModel.initialize(maxLoadedChunks);
    Triangles.initialize(maxLoadedChunks);

    auto e = Registry.create();
    Registry.emplace<ChunkRenderable>(e, &chunkModel, Display.getTerrainShaderID(),
                                      RenderLayer::Terrain, true);
    if (genPipeline.isLoaded) return;

    genPipeline.isLoaded = false;
    genPipeline.isLoading = true;

    // Prime the world out to the same 2 * lookUpRadius boundary destructGrids() protects, so
    // nothing immediately falls outside the destruction window and gets torn down right after
    // the initial load.
    lookAhead(2 * TerrainConfig::lookUpRadius);
    std::cout << "Completed initial lookAhead" << std::endl;
}

void ChunkManager::regenerateTerrain() {
    // chunkCollisionGrid/Triangles are read every tick by the physics/collision FixedRateClock
    // threads (see CLAUDE.md's architecture notes) -- pause them before tearing that state down
    // on the main thread so a callback mid-tick can't race the reset. stop() joins the ticker
    // thread, so nothing is still in flight once this returns.
    if (Game::clock120) Game::clock120->stop();
    if (Game::clock240) Game::clock240->stop();

    for (size_t i = 0; i < chunkModel.maxLoadedChunks; i++) {
        if (chunkModel.slots[i].active) chunkModel.unloadChunk(static_cast<int>(i));
    }
    chunkCollisionGrid.clear();
    loadedChunks.clear();
    chunkVertices.clear();

    genPipeline.creationTaskQueue.clear();
    genPipeline.attributeGenerationQueue.clear();
    // These are still generating on worker threads at the old triangleCount -- wait for them to
    // land rather than discarding the futures, so nothing tries to write into a std::async'd
    // TerrainMeshData after ChunkModel's buffers have already been reallocated out from under it.
    for (auto& future : genPipeline.attributeGenerationFutures) future.wait();
    genPipeline.attributeGenerationFutures.clear();
    genPipeline.processingChunks.clear();
    genPipeline.triangleGenerationTasks.clear();
    genPipeline.totalChunksLoaded = 0;
    genPipeline.totalChunksLoading = 0;
    genPipeline.isLoaded = false;
    genPipeline.isLoading = true;

    int maxLoadedChunks = (4 * TerrainConfig::lookUpRadius) * (4 * TerrainConfig::lookUpRadius);
    chunkModel.initialize(maxLoadedChunks);
    Triangles.initialize(maxLoadedChunks);

    lookAhead(2 * TerrainConfig::lookUpRadius);

    if (Game::clock120) Game::clock120->start();
    if (Game::clock240) Game::clock240->start();
}

void ChunkManager::update() {
    ZoneScoped;
    {
    ZoneScopedN("ChunkManager::update: lookAhead");
    lookAhead(TerrainConfig::lookUpRadius);
    }
    {
    ZoneScopedN("ChunkManager::update: destructGrids");
    destructGrids();
    }
    {
    ZoneScopedN("ChunkManager::update: genPipeline.runIfNeeded");
    genPipeline.runIfNeeded();
    }
}
void ChunkManager::lookAhead(int lookUpRadius) {
    ZoneScoped;
    CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);

    glm::vec3 cameraPosition = cameraState.cameraPosition;
    glm::ivec2 initialGridCoords = GridHelper::worldToChunkIndex(cameraPosition);

    int tasksAdded = 0;
    for (int x = initialGridCoords.x - lookUpRadius; x < initialGridCoords.x + lookUpRadius; x++) {
        for (int z = initialGridCoords.y - lookUpRadius; z < initialGridCoords.y + lookUpRadius;
             z++) {
            glm::ivec2 currentGrid = glm::ivec2(x, z);

            if (loadedChunks.find(currentGrid) != loadedChunks.end() ||
                genPipeline.processingChunks.find(currentGrid) !=
                    genPipeline.processingChunks.end()) {
                continue;
            } else {
                genPipeline.addChunkCreationTask(ChunkTask(currentGrid));
                tasksAdded++;
            }
        }
    }
    ZoneValue(tasksAdded);
}

void ChunkManager::destructGrids() {
    ZoneScoped;
    CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);

    glm::vec3 cameraPosition = cameraState.cameraPosition;
    glm::ivec2 initialGridCoords = GridHelper::worldToChunkIndex(cameraPosition);

    int destructionRadius = 2 * TerrainConfig::lookUpRadius;

    ZoneValue(chunkModel.maxLoadedChunks);
    int destructedCount = 0;
    bool didRun = false;
    for (size_t i = 0; i < chunkModel.maxLoadedChunks; i++) {
        auto& slot = chunkModel.slots[i];
        if (!slot.active) continue;

        if (slot.aabbMin.x < (initialGridCoords.x - destructionRadius) * TerrainConfig::gridSize ||
            slot.aabbMin.z < (initialGridCoords.y - destructionRadius) * TerrainConfig::gridSize ||
            slot.aabbMax.x > (initialGridCoords.x + destructionRadius) * TerrainConfig::gridSize ||
            slot.aabbMax.z > (initialGridCoords.y + destructionRadius) * TerrainConfig::gridSize) {
            glm::ivec2 destructedGridCoords =
                GridHelper::worldToChunkIndex(glm::vec3(slot.aabbMin.x, 0, slot.aabbMin.z));

            // If this chunk's triangles are still being built incrementally (spread across
            // multiple runIfNeeded() calls), cancel the in-flight task along with the rest of
            // the chunk's state - everything here runs synchronously on the main thread, so
            // there's no race to wait out, just state to clean up consistently.
            auto taskIt = genPipeline.triangleGenerationTasks.find(destructedGridCoords);
            if (taskIt != genPipeline.triangleGenerationTasks.end() &&
                !taskIt->second.isGenerated) {
                genPipeline.triangleGenerationTasks.erase(taskIt);
            }

            didRun = true;
            destructedCount++;
            chunkModel.unloadChunk(static_cast<int>(i));
            chunkCollisionGrid.erase(destructedGridCoords);
            loadedChunks.erase(destructedGridCoords);
            Triangles.remove(destructedGridCoords);
        }
    }
    ZoneValue(destructedCount);

    if (didRun) {
        EnvironmentState::worldMin.x =
            (initialGridCoords.x - destructionRadius) * TerrainConfig::gridSize;
        EnvironmentState::worldMin.y =
            (initialGridCoords.y - destructionRadius) * TerrainConfig::gridSize;
        EnvironmentState::worldMax.x =
            (initialGridCoords.x + destructionRadius) * TerrainConfig::gridSize;
        EnvironmentState::worldMax.y =
            (initialGridCoords.y + destructionRadius) * TerrainConfig::gridSize;
    }
}

// distance < sqrt(pow(closestX, 2) + pow(closestZ, 2))
CollisionShapeGrid* ChunkManager::getTerrainAt(const glm::vec3& worldPosition) {
    auto gridCoords = GridHelper::worldToChunkIndex(worldPosition);
    auto it = chunkCollisionGrid.find(gridCoords);
    return it != chunkCollisionGrid.end() ? it->second.get() : nullptr;
}

bool ChunkManager::chunkExistsDeployed(const glm::ivec2& gridCoords) const {
    return chunkCollisionGrid.find(gridCoords) != chunkCollisionGrid.end();
}