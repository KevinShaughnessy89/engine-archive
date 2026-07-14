#include "ChunkManager.hpp"

#include "components/rendering/CameraState.hpp"
#include "components/rendering/ChunkRenderable.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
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
    chunkModel.initialize((TerrainConfig::lookUpRadius + 1) * (TerrainConfig::lookUpRadius + 1));

    auto e = Registry.create();
    Registry.emplace<ChunkRenderable>(e, &chunkModel, Display.getTerrainShaderID(),
                                      RenderLayer::Terrain, true);
    if (genPipeline.isLoaded) return;

    genPipeline.isLoaded = false;
    genPipeline.isLoading = true;

    lookAhead();
    std::cout << "Completed initial lookAhead" << std::endl;

    TerrainConfig::lookUpRadius /= 2;
}

void ChunkManager::update() {
    lookAhead();
    destructGrids();

    genPipeline.runIfNeeded();
}

void ChunkManager::lookAhead() {
    CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);

    glm::vec3 cameraPosition = cameraState.cameraPosition;
    glm::ivec2 initialGridCoords = worldToChunkIndex(cameraPosition);

    for (int x = initialGridCoords.x - TerrainConfig::lookUpRadius;
         x < initialGridCoords.x + TerrainConfig::lookUpRadius; x++) {
        for (int z = initialGridCoords.y - TerrainConfig::lookUpRadius;
             z < initialGridCoords.y + TerrainConfig::lookUpRadius; z++) {
            glm::ivec2 currentGrid = glm::ivec2(x, z);

            if (loadedChunks.find(currentGrid) != loadedChunks.end() ||
                genPipeline.processingChunks.find(currentGrid) !=
                    genPipeline.processingChunks.end()) {
                continue;
            } else {
                genPipeline.addChunkCreationTask(ChunkTask(currentGrid));
            }
        }
    }
}

void ChunkManager::destructGrids() {
    CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);

    glm::vec3 cameraPosition = cameraState.cameraPosition;
    glm::ivec2 initialGridCoords = worldToChunkIndex(cameraPosition);

    bool didRun = false;
    for (size_t i = 0; i < chunkModel.maxLoadedChunks; i++) {
        auto& slot = chunkModel.slots[i];
        if (!slot.active) continue;

        if (slot.aabbMin.x <
                (initialGridCoords.x - TerrainConfig::lookUpRadius) * TerrainConfig::gridSize ||
            slot.aabbMin.z <
                (initialGridCoords.y - TerrainConfig::lookUpRadius) * TerrainConfig::gridSize ||
            slot.aabbMax.x >
                (initialGridCoords.x + TerrainConfig::lookUpRadius) * TerrainConfig::gridSize ||
            slot.aabbMax.z >
                (initialGridCoords.y + TerrainConfig::lookUpRadius) * TerrainConfig::gridSize) {
            didRun = true;
            chunkModel.unloadChunk(static_cast<int>(i));
            chunkCollisionGrid.erase(
                worldToChunkIndex(glm::vec3(slot.aabbMin.x, 0, slot.aabbMin.z)));
            loadedChunks.erase(worldToChunkIndex(glm::vec3(slot.aabbMin.x, 0, slot.aabbMin.z)));
        }
    }

    if (didRun) {
        EnvironmentState::worldMin.x =
            (initialGridCoords.x - TerrainConfig::lookUpRadius) * TerrainConfig::gridSize;
        EnvironmentState::worldMin.y =
            (initialGridCoords.y - TerrainConfig::lookUpRadius) * TerrainConfig::gridSize;
        EnvironmentState::worldMax.x =
            (initialGridCoords.x + TerrainConfig::lookUpRadius) * TerrainConfig::gridSize;
        EnvironmentState::worldMax.y =
            (initialGridCoords.y + TerrainConfig::lookUpRadius) * TerrainConfig::gridSize;
    }
}

// distance < sqrt(pow(closestX, 2) + pow(closestZ, 2))
CollisionShapeGrid* ChunkManager::getTerrainAt(const glm::vec3& worldPosition) {
    auto gridCoords = worldToChunkIndex(worldPosition);
    auto it = chunkCollisionGrid.find(gridCoords);
    return it != chunkCollisionGrid.end() ? it->second.get() : nullptr;
}

bool ChunkManager::chunkExistsDeployed(const glm::ivec2& gridCoords) const {
    return chunkCollisionGrid.find(gridCoords) != chunkCollisionGrid.end();
}

glm::ivec2 ChunkManager::worldToChunkIndex(glm::vec3 worldCoordinates) {
    return {static_cast<int>(std::floor(worldCoordinates.x / TerrainConfig::gridSize)),
            static_cast<int>(std::floor(worldCoordinates.z / TerrainConfig::gridSize))};
}

glm::vec2 ChunkManager::chunkIndexToWorldOrigin(int chunkX, int chunkZ) {
    return {chunkX * TerrainConfig::gridSize, chunkZ * TerrainConfig::gridSize};
}