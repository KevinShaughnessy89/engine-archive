#include "ChunkManager.hpp"

#include "components/rendering/CameraState.hpp"
#include "components/rendering/ChunkRenderable.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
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
    chunkModel.initialize(256);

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

    genPipeline.runIfNeeded();
}

void ChunkManager::lookAhead() {
    auto view = Registry.view<CameraState>();
    CameraState& cameraState = Registry.get<CameraState>(view.front());

    glm::vec3 cameraPosition = cameraState.cameraPosition;
    glm::ivec2 initialGridCoords = worldToChunkIndex(cameraPosition);

    for (int x = initialGridCoords.x - TerrainConfig::lookUpRadius;
         x <= initialGridCoords.x + TerrainConfig::lookUpRadius; x++) {
        for (int z = initialGridCoords.y - TerrainConfig::lookUpRadius;
             z <= initialGridCoords.y + TerrainConfig::lookUpRadius; z++) {
            glm::ivec2 currentGrid = glm::ivec2(x, z);

            bool existingChunk = genPipeline.chunkExists(currentGrid);

            if (existingChunk) {
                continue;
            }

            float chunkMinX = x * TerrainConfig::gridSize;
            float chunkMinZ = z * TerrainConfig::gridSize;
            float chunkMaxX = chunkMinX + TerrainConfig::gridSize;
            float chunkMaxZ = chunkMinZ + TerrainConfig::gridSize;

            float closestX = std::clamp(cameraPosition.x, chunkMinX, chunkMaxX);
            float closestZ = std::clamp(cameraPosition.z, chunkMinZ, chunkMaxZ);
            float distance = glm::distance(glm::vec2(cameraPosition.x, cameraPosition.z),
                                           glm::vec2(closestX, closestZ));

            if (distance <= TerrainConfig::lookUpRadius * TerrainConfig::gridSize) {  //
                genPipeline.addChunkCreationTask(
                    ChunkTask(currentGrid, glm::vec2(closestX, closestZ)));
            }
        }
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