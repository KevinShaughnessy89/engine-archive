#include "ChunkManager.hpp"
#include "rendering/ShaderProgram.hpp"
#include "environment/Terrain.hpp"
#include "environment/TerrainTriangle.hpp"
#include "core/Core.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Model.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/TerrainMeshGenerator.hpp"
#include <ctime>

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

void ChunkManager::generateSeed() {    
    this->currentSeed = static_cast<uint32_t>(std::time(nullptr));
    std::cout << "Generated seed: " << currentSeed << std::endl;
}

void ChunkManager::init() {

    generateSeed();

    heightMapGenerator = new HeightMapGenerator(currentSeed);
    
    // int minX = 0;
    // int maxX = gridSize * 2;
    // int minZ = 0;
    // int maxZ = gridSize * 2;
        
    terrainMeshGenerator = new TerrainMeshGenerator(useTriangleStrips);
}

void ChunkManager::update() {

    // Handle case where player moves far enough that a new chunk must be created.
    lookAhead();
    // updateCurrentGrid();
    // delete distant chunks
}

void ChunkManager::lookAhead() {

    glm::vec3 cameraPosition = Camera.getCameraPosition();

    glm::ivec2 initialGridCoords = Chunk::worldToChunkIndex(cameraPosition);

    bool chunksCreated = false;
    for (int x = initialGridCoords.x - lookUpRadius; x < initialGridCoords.x + lookUpRadius; x++) {
        for (int z = initialGridCoords.y - lookUpRadius; z < initialGridCoords.y + lookUpRadius; z++) {
        
        glm::ivec2 currentGrid = glm::ivec2(x,z);

        bool existingChunk = chunkExists(currentGrid);

        if (existingChunk || loadingChunks.count(currentGrid) > 0) {
            continue;
        }

        float chunkMinX = x * gridSize;
        float chunkMinZ = z * gridSize;
        float chunkMaxX = chunkMinX + gridSize;
        float chunkMaxZ = chunkMinZ + gridSize;

        float closestX = std::clamp(cameraPosition.x, chunkMinX, chunkMaxX);
        float closestZ = std::clamp(cameraPosition.z, chunkMinZ, chunkMaxZ);

        float distance = glm::distance(glm::vec2(cameraPosition.x, cameraPosition.z), glm::vec2(closestX, closestZ));

            // consider adding + chunkDiagonal (using pythogoras)
            if (distance <= lookUpRadius) {
                chunksCreated = true;
                loadingChunks.insert(currentGrid);
                futures.emplace_back(std::async(std::launch::async, [this, closestX, closestZ]() {
                    loadChunkAtPosition(glm::vec3(closestX, 0.0f, closestZ));
                }));
            }
        }
    }

    bool isTerrainReady = false;

    std::cout << "chunksCreated: " << chunksCreated << std::endl;
    if (futures.size() > 0) {
        
        for (auto it = futures.begin(); it != futures.end();) {
            if (it->wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                if (it->valid()) it->get();
                it = futures.erase(it);
                isTerrainReady = true;
            } else {
                it++;
            }
        }
        if (isTerrainReady) sendTerrainToRenderer();
    }

    std::cout << "Look ahead completed." << std::endl;
}

void ChunkManager::loadChunkAtPosition(const glm::vec3& position) {

    glm::ivec2 gridCoords = Chunk::worldToChunkIndex(position);

    if (!chunkExists({gridCoords.x, gridCoords.y})) {

        int minX = gridCoords.x * gridSize;
        int maxX = minX + gridSize;
        int minZ = gridCoords.y * gridSize;
        int maxZ = minZ + gridSize;

        Terrain* newTerrain = terrainMeshGenerator->createTerrain(heightMapGenerator, gridSize, minX, maxX, minZ, maxZ, triangleCount);

        Chunk* newChunk = new Chunk(newTerrain, minX, minZ);
        
        chunkGrid[{gridCoords.x, gridCoords.y}] = newChunk;

    } else {
        return;
    }
}

bool ChunkManager::chunkExists(const glm::ivec2& gridCoords) {
    return chunkGrid.find({gridCoords.x, gridCoords.y}) != chunkGrid.end();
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

void ChunkManager::sendTerrainToRenderer() {
    static int chunkCount = 0;
    
    for (const auto& [pair, chunk] : chunkGrid) {

        if (chunk->isNew) {
            std::string batchNumber = std::string("terrain") + std::to_string(++chunkCount);
                    
            Display.getBatchRenderer().createBatch(
                batchNumber,
                Display.getTerrainShader()
            );

            std::cout << "created batch: " << batchNumber << std::endl;
            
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
       
}