#define ENABLE_LOGGING

#include "ChunkManager.hpp"
#include "rendering/ShaderProgram.hpp"
#include "environment/TerrainTriangle.hpp"
#include "core/Core.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Model.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "common/log.hpp"
#include <ctime>
#include <condition_variable>
#include <thread>

std::vector<TerrainTriangle*> Chunk::getTerrainTriangles() {
    return terrain->getTerrainTriangles();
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
}

void ChunkManager::update() {


    if (!taskQueue.empty()) {
        processTaskQueue();
    }

    for (auto it = futures.begin(); it != futures.end(); ) {
        if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            Chunk* chunk = it->get();
            chunk->generateTerrain(terrainMeshGenerator);
            chunkGrid[chunk->gridCoords] = chunk;
            GLuint normalMapTextureValue = terrainMeshGenerator->generateNormalMapTexture(
                chunk->meshData.normalMapData, chunk->minX, chunk->minZ, chunk->maxX, chunk->maxZ);
            Texture* geometryNormalMap = new Texture2D(normalMapTextureValue, "geometryNormalMap", "2D", "");
            chunk->terrain->getModel()->addTexture(geometryNormalMap);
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
    // std::cout << "Camera Postion: " << cameraPosition.x << " " << cameraPosition.y << " " << cameraPosition.z << std::endl;
    glm::ivec2 initialGridCoords = Chunk::worldToChunkIndex(cameraPosition);
    // std::cout << "initialGridCoords: " << initialGridCoords.x << " " << initialGridCoords.y << std::endl;
    // Should be <= for symmetry?
    for (int x = initialGridCoords.x - lookUpRadius; x <= initialGridCoords.x + lookUpRadius; x++) {
        for (int z = initialGridCoords.y - lookUpRadius; z <= initialGridCoords.y + lookUpRadius; z++) {
        
            glm::ivec2 currentGrid = glm::ivec2(x,z);
    // std::cout << "currentGrid: " << currentGrid.x << " " << currentGrid.y << std::endl;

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
            float distance = glm::distance(glm::vec2(cameraPosition.x, cameraPosition.z), glm::vec2(closestX, closestZ));

            if (distance <= lookUpRadius * gridSize || distance < sqrt(pow(closestX, 2) + pow(closestZ, 2))) {
                LOG("Creating new chunk at gridCoords " << currentGrid.x << " " << currentGrid.y << std::endl);
                taskQueue.push_back(ChunkTask(currentGrid, glm::vec2(closestX, closestZ)));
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


    LOG("GridCoords: (" << gridCoords.x << ", " << gridCoords.y << ")\n");
    // LOG("gridSize: " << gridSize << "\n");
    // LOG("minX: " << minX << ", maxX: " << maxX << "\n");
    // LOG("minZ: " << minZ << ", maxZ: " << maxZ << "\n");

        TerrainMeshData meshData = terrainMeshGenerator->generateMeshData(gridSize, minX, maxX, minZ, maxZ);
        Chunk* newChunk = new Chunk(meshData, gridCoords, minX, maxX, minZ, maxZ);
        
        return newChunk;
}

bool ChunkManager::chunkExists(const glm::ivec2& gridCoords) {
    return std::any_of(taskQueue.begin(), taskQueue.end(), [gridCoords](const ChunkTask& task) {
        return task.gridCoords.x == gridCoords.x && task.gridCoords.y == gridCoords.y;
    }) || chunkGrid.find(gridCoords) != chunkGrid.end() || processingChunks.contains(gridCoords);
}

Terrain* ChunkManager::changeTerrain() {
    changeGridX = false;
    changeGridZ = false;
    currentTerrain = getTerrainAt(Camera.getCameraPosition());
}

Terrain* ChunkManager::getTerrainAt(const glm::vec3& position) {
    glm::ivec2 chunkIndices = Chunk::worldToChunkIndex(position);
    auto it = chunkGrid.find(chunkIndices);
    return (it != chunkGrid.end()) ? it->second->terrain : nullptr;
}

void ChunkManager::updateCurrentGrid() {
    // convert world coordinates to grid coordinates
    glm::ivec2 gridCoords = Chunk::worldToChunkIndex(Camera.getCameraPosition());
    // check if grid coordinates correspond to current grid coordinates
    if (gridCoords.x != currentGridX_CAMERA || gridCoords.y != currentGridZ_CAMERA) {
        currentGridX_CAMERA = gridCoords.x;
        currentGridZ_CAMERA = gridCoords.y;
        currentTerrain = chunkGrid[gridCoords]->terrain;
        changeGridX = true;
        changeGridZ = true;
    }
}

bool ChunkManager::checkGridFlags() {
    return changeGridX || changeGridZ;
}

Terrain* ChunkManager::getCurrentTerrain() {
    return currentTerrain;
}

void ChunkManager::sendTerrainToRenderer(Chunk* chunk) {
    static int chunkCount = 0;
    
    if (chunk->isNew) {

        std::string batchNumber = std::string("terrain") + std::to_string(++chunkCount);
                
        Display.getBatchRenderer().createBatch(
            batchNumber,
            Display.getTerrainShader()
        );
        
        
        Display.getBatchRenderer().addGlobalUniforms(
            batchNumber,
            std::make_pair(std::string("view"), Camera.getViewMatrix()),
            std::make_pair(std::string("projection"), Display.getPerspectiveMatrix()),
            std::make_pair(std::string("viewPos"), Camera.getCameraPosition())
        );

        Display.getBatchRenderer().addModelUniforms(
            batchNumber,
            chunk->terrain->getModel(),
            std::make_pair(std::string("model"), chunk->terrain->getModelMatrix()),
            std::make_pair(std::string("inverseTranspose"), chunk->terrain->getModel()->getInverseTranspose())
        );

        chunk->isNew = false;
    }
}