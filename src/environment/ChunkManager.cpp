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

std::vector<TerrainTriangle*> Chunk::getTerrainTriangles() {
    std::vector<TerrainTriangle*> result;
    if (!this->terrain) return result;
    return this->terrain->triangles;
}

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

bool Chunk::generateTerrain(TerrainMeshGenerator* meshGenerator) {
    Model* terrainModel = meshGenerator->createModelFromMeshData(meshData);
    this->terrain = new Terrain(terrainModel, meshData.triangles, terrainGrid, size, minX, maxX,
                                minZ, maxZ, triangleCount);

    if (terrainModel && terrain) return true;
    return false;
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
    terrainMeshGenerator = new TerrainMeshGenerator(triangleCount, useTriangleStrips);

    Display.getBatchRenderer().createBatch("terrain", Display.getTerrainShader());
    Display.getBatchRenderer().addGlobalUniforms(
        "terrain", std::make_pair<std::string, glm::vec3>("viewPos", glm::vec3(0.0f)),
        std::make_pair(std::string("model"), glm::mat4(1.0f)),
        std::make_pair(std::string("projection"), glm::mat4(1.0f)),
        std::make_pair(std::string("view"), glm::mat4(1.0f)));

    isLoading = true;
}

void ChunkManager::update() {
    if (!taskQueue.empty()) {
        processTaskQueue();
    }

    for (auto it = futures.begin(); it != futures.end();) {
        if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            Chunk* chunk = it->get();
            chunk->generateTerrain(terrainMeshGenerator);
            chunkGrid[chunk->gridCoords] = chunk;
            sendTerrainToRenderer(chunk);
            processingChunks.erase(chunk->gridCoords);
            it = futures.erase(it);
        } else {
            ++it;
        }
    }

    lookAhead();
}

void ChunkManager::lookAhead() {
    glm::vec3 cameraPosition = Camera.getCameraPosition();
    // std::cout << "Camera Postion: " << cameraPosition.x << " " << cameraPosition.y << " " <<
    // cameraPosition.z << std::endl;
    glm::ivec2 initialGridCoords = Chunk::worldToChunkIndex(cameraPosition);
    // std::cout << "initialGridCoords: " << initialGridCoords.x << " " << initialGridCoords.y
    // << std::endl; Should be <= for symmetry?
    for (int x = initialGridCoords.x - lookUpRadius; x <= initialGridCoords.x + lookUpRadius; x++) {
        for (int z = initialGridCoords.y - lookUpRadius; z <= initialGridCoords.y + lookUpRadius;
             z++) {
            glm::ivec2 currentGrid = glm::ivec2(x, z);
            // std::cout << "currentGrid: " << currentGrid.x << " " << currentGrid.y <<
            // std::endl;

            bool existingChunk = chunkExists(currentGrid);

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

            if (distance <= lookUpRadius * gridSize ||
                distance < sqrt(pow(closestX, 2) + pow(closestZ, 2))) {
                // LOG("Creating new chunk at gridCoords " << currentGrid.x << " " <<
                // currentGrid.y
                // << std::endl);
                taskQueue.push_back(ChunkTask(currentGrid, glm::vec2(closestX, closestZ)));
                if (isLoading) totalChunksLoading++;
                processingChunks.insert(currentGrid);
            }
        }
    }
}

void ChunkManager::processTaskQueue() {
    while (!taskQueue.empty()) {
        ChunkTask task = taskQueue.front();
        taskQueue.pop_front();

        futures.emplace_back(std::async(std::launch::async, [this, task]() {
            return loadChunkAtPosition(glm::ivec2(task.gridCoords.x, task.gridCoords.y));
        }));
    }
}
Chunk* ChunkManager::loadChunkAtPosition(const glm::ivec2& gridCoords) {
    int minX = gridCoords.x * gridSize;
    int maxX = minX + gridSize;
    int minZ = gridCoords.y * gridSize;
    int maxZ = minZ + gridSize;

    // LOG("GridCoords: (" << gridCoords.x << ", " << gridCoords.y << ")\n");
    // LOG("gridSize: " << gridSize << "\n");
    // LOG("minX: " << minX << ", maxX: " << maxX << "\n");
    // LOG("minZ: " << minZ << ", maxZ: " << maxZ << "\n");

    TerrainMeshData meshData =
        terrainMeshGenerator->generateMeshData(gridSize, minX, maxX, minZ, maxZ);
    TerrainGrid* terrainGrid =
        new TerrainGrid(gridSize, glm::vec2(minX, minZ), glm::vec2(maxX, maxZ), meshData.triangles);
    Chunk* newChunk = new Chunk(meshData, terrainGrid, gridCoords);

    if (isLoading) {
        totalChunksLoaded++;
        if (totalChunksLoaded >= 32) isLoading = false;
    }

    return newChunk;
}

bool ChunkManager::chunkExists(const glm::ivec2& gridCoords) {
    return std::any_of(taskQueue.begin(), taskQueue.end(),
                       [gridCoords](const ChunkTask& task) {
                           return task.gridCoords.x == gridCoords.x &&
                                  task.gridCoords.y == gridCoords.y;
                       }) ||
           chunkGrid.find(gridCoords) != chunkGrid.end() || processingChunks.contains(gridCoords);
}

bool ChunkManager::chunkExistsDeployed(const glm::ivec2& gridCoords) {
    return chunkGrid.find(gridCoords) != chunkGrid.end();
}

Chunk* ChunkManager::getChunk(const glm::vec3& worldPosition) {
    auto gridCoords = Chunk::worldToChunkIndex(worldPosition);
    return chunkGrid[gridCoords];
}

std::vector<std::vector<float>> ChunkManager::getHeightMap(glm::vec3 worldPosition) {
    glm::ivec2 gridCoords = Chunk::worldToChunkIndex(worldPosition);
    auto heightMap = chunkGrid[gridCoords]->meshData.heightMap;
}

Terrain* ChunkManager::getTerrainAt(const glm::vec3& position) {
    glm::ivec2 chunkIndices = Chunk::worldToChunkIndex(position);
    auto it = chunkGrid.find(chunkIndices);
    return (it != chunkGrid.end()) ? it->second->terrain : nullptr;
}

Terrain* ChunkManager::getCurrentTerrain() {
    return currentTerrain;
}

void ChunkManager::sendTerrainToRenderer(Chunk* chunk) {
    if (chunk->isNew) {
        Display.getBatchRenderer().addModelToBatch("terrain", chunk->terrain);

        chunk->isNew = false;
    }
}