#include "core/PrecompiledHeader.hpp"
#define ENABLE_LOGGING

#include "ChunkManager.hpp"

#include <condition_variable>
#include <ctime>
#include <thread>

#include "common/log.hpp"
#include "core/Core.hpp"
#include "environment/Terrain.hpp"
#include "environment/TerrainGrid.hpp"
#include "environment/TerrainMeshGenerator.hpp"
#include "environment/TerrainTriangle.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"

std::vector<TerrainTriangle*> ChunkManager::getAdjacentGridTriangles(
    const glm::vec3 worldPosition) {
    auto centerGrid = Chunk::worldToChunkIndex(worldPosition);

    std::vector<TerrainTriangle*> result;

    // Check 3x3 grid: center cell + 8 adjacent cells
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dz = -1; dz <= 1; ++dz) {
            glm::ivec2 grid = glm::ivec2(centerGrid.x + dx, centerGrid.y + dz);

            if (!chunkExistsDeployed(grid)) {
                continue;
            }

            auto triangles = chunkGrid[grid]->getTerrainTriangles();

            result.insert(result.end(), triangles.begin(), triangles.end());
        }
    }
    return result;
}

uint32_t ChunkManager::hash(uint32_t x) {
    x ^= x >> 16;
    x *= 0x85ebca6b;
    x ^= x >> 13;
    x *= 0xc2b2ae35;
    x ^= x >> 16;
    return x ^ 0x7fffffff;
}

void ChunkManager::init() {
    if (genPipeline.isLoaded) return;

    genPipeline.isLoaded = false;
    genPipeline.isLoading = true;

    Display.getBatchRenderer().createBatch("terrain", Display.getTerrainShader());
    Display.getBatchRenderer().addGlobalUniforms(
        "terrain", std::make_pair<std::string, glm::vec3>("viewPos", glm::vec3(0.0f)),
        std::make_pair(std::string("model"), glm::mat4(1.0f)),
        std::make_pair(std::string("projection"), glm::mat4(1.0f)),
        std::make_pair(std::string("view"), glm::mat4(1.0f)),
        std::make_pair(std::string("sunPosition"), glm::vec3(0.f)),
        std::make_pair(std::string("worldMin"), glm::vec3(0.f)),
        std::make_pair(std::string("globalMinHeight"), 0.f),
        std::make_pair(std::string("globalMaxHeight"), 0.f),
        std::make_pair(std::string("worldMax"), glm::vec3(0.f)));

    lookAhead();
    std::cout << "Completed initial lookAhead" << std::endl;

    lookUpRadius /= 2;
}

void ChunkManager::update() {
    lookAhead();

    genPipeline.runIfNeeded();
}

void ChunkManager::lookAhead() {
    glm::vec3 cameraPosition = Camera.getCameraPosition();
    glm::ivec2 initialGridCoords = Chunk::worldToChunkIndex(cameraPosition);
    for (int x = initialGridCoords.x - lookUpRadius; x <= initialGridCoords.x + lookUpRadius; x++) {
        for (int z = initialGridCoords.y - lookUpRadius; z <= initialGridCoords.y + lookUpRadius;
             z++) {
            glm::ivec2 currentGrid = glm::ivec2(x, z);

            bool existingChunk = genPipeline.chunkExists(currentGrid);

            if (existingChunk) {
                continue;
            }

            float chunkMinX = x * gridSize;
            float chunkMinZ = z * gridSize;
            float chunkMaxX = chunkMinX + gridSize;
            float chunkMaxZ = chunkMinZ + gridSize;

            float closestX = std::clamp(cameraPosition.x, chunkMinX, chunkMaxX);
            float closestZ = std::clamp(cameraPosition.z, chunkMinZ, chunkMaxZ);
            float distance = glm::distance(glm::vec2(cameraPosition.x, cameraPosition.z),
                                           glm::vec2(closestX, closestZ));

            if (distance <= lookUpRadius * gridSize) {  //
                genPipeline.addChunkCreationTask(
                    ChunkTask(currentGrid, glm::vec2(closestX, closestZ)));
            }
        }
    }
}

// distance < sqrt(pow(closestX, 2) + pow(closestZ, 2))
Chunk* ChunkManager::getChunk(const glm::vec3& worldPosition) {
    auto gridCoords = Chunk::worldToChunkIndex(worldPosition);
    return chunkGrid[gridCoords];
}

std::vector<std::vector<float>> ChunkManager::getHeightMap(glm::vec3 worldPosition) {
    glm::ivec2 gridCoords = Chunk::worldToChunkIndex(worldPosition);
    auto heightMap = chunkGrid[gridCoords]->meshData.heightMap2D;
    return heightMap;
}

Terrain* ChunkManager::getTerrainAt(const glm::vec3& position) {
    glm::ivec2 chunkIndices = Chunk::worldToChunkIndex(position);
    auto it = chunkGrid.find(chunkIndices);
    return (it != chunkGrid.end()) ? it->second->terrain : nullptr;
}

Terrain* ChunkManager::getCurrentTerrain() {
    return currentTerrain;
}

bool ChunkManager::chunkExistsDeployed(const glm::ivec2& gridCoords) const {
    return chunkGrid.find(gridCoords) != chunkGrid.end();
}

float ChunkManager::getGlobalMinHeight() {
    return genPipeline.getGlobalMinHeight();
}

float ChunkManager::getGlobalMaxHeight() {
    return genPipeline.getGlobalMaxHeight();
}
