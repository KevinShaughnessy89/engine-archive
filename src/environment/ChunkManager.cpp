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

Chunk::Chunk(Terrain* terrain, int minX, int minZ, int gridSize) : chunkTerrain(terrain), minX(minX), minZ(minZ), gridSize(gridSize), generated(false) {
}


std::vector<TerrainTriangle*> Chunk::getChunkTerrainTriangles() {
    return chunkTerrain->getTerrainTriangles();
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

    float baseX = 0;
    float baseZ = 0;

    for (int xOffset = 0; xOffset <= 1; ++xOffset) {
        for (int zOffset = 0; zOffset <= 1; ++zOffset) {
            glm::vec3 chunkPosition(
                baseX + (xOffset * gridSize),
                Camera.getCameraPosition().y,
                baseZ + (zOffset * gridSize)
            );
            std::cout << "Loading chunk at position: " << chunkPosition.x << ", " << chunkPosition.z << std::endl;
            loadChunkAtPosition(chunkPosition);
        }
    }
    // currentTerrain = getTerrainAt(Camera.getCameraPosition());
    // currentGridX_CAMERA = baseX;
    // currentGridZ_CAMERA = baseZ;

    std::cout << "Initial four chunks loaded." << std::endl;

    sendTerrainToRenderer();
}

void ChunkManager::update() {

    // Handle case where player moves far enough that a new chunk must be created.
    lookAhead();
    // updateCurrentGrid();
    // delete distant chunks
}

std::pair<glm::vec3, glm::vec3> ChunkManager::calculateWorldBounds() {
    glm::vec3 worldMin = glm::vec3(std::numeric_limits<float>::max());
    glm::vec3 worldMax = glm::vec3(-std::numeric_limits<float>::max());
    for (const auto& [location, chunk] : chunkGrid) {
        auto worldMinMax = gridToWorldCoords(location);
        worldMin = glm::min(worldMinMax.first, worldMin);
        worldMax = glm::max(worldMinMax.second, worldMax);
    }
    return std::make_pair(worldMin, worldMax);
}

void ChunkManager::lookAhead() {

    glm::vec3 cameraPosition = Camera.getCameraPosition();

    int chunkX = static_cast<int>(cameraPosition.x / gridSize);
    int chunkZ = static_cast<int>(cameraPosition.z / gridSize);

    for (int x = chunkX - lookUpRadius; x < chunkX + lookUpRadius; x++) {
        if (x < 0) continue;
        for (int z = chunkZ - lookUpRadius; z < chunkZ + lookUpRadius; z++) {
            if (z < 0) continue;
            
            float centerX = x * gridSize + gridSize / 2.0f;
            float centerZ = z * gridSize + gridSize / 2.0f;

            float distance = glm::distance(glm::vec2(cameraPosition.x, cameraPosition.z), glm::vec2(centerX, centerZ)) < lookUpRadius;

            // consider adding + chunkDiagonal (using pythogoras)
            if (distance <= lookUpRadius) {
                loadChunkAtPosition(glm::vec3(centerX, 0.0f, centerZ));
            }
        }
    }

    sendTerrainToRenderer();
    std::cout << "Look ahead completed." << std::endl;
}

void ChunkManager::loadChunkAtPosition(const glm::vec3& position) {

    auto gridCoords = worldToGridCoords(position);
    if (!chunkExists({gridCoords.first, gridCoords.second})) {

        std::cout << "Creating new chunk at " << position.x << ", " << position.z;
        int minX = gridCoords.first * gridSize;
        int maxX = minX + gridSize;
        int minZ = gridCoords.second * gridSize;
        int maxZ = minZ + gridSize;

        std::cout << "minX: " << minX << " maxX: " << maxX << "minZ: " << minZ << " maxZ: " << maxZ << std::endl;

        heightMapGenerator->generate(minX, maxX, minZ, maxZ);

        Terrain* newTerrain = terrainMeshGenerator->createTerrain(heightMapGenerator, gridSize, minX, maxX, minZ, maxZ, triangleCount);

        Chunk* newChunk = new Chunk(newTerrain, minX, minZ, gridSize);
        
        chunkGrid[{gridCoords.first, gridCoords.second}] = newChunk;

        std::cout << "loaded chunk for gridCoords" << gridCoords.first << ", " << gridCoords.second << std::endl;
    } else {
        std::cout << "chunk already exists for gridCoords" << gridCoords.first << ", " << gridCoords.second << std::endl;
    }
}

bool ChunkManager::chunkExists(const std::pair<int, int>& gridCoords) {
    return chunkGrid.find(gridCoords) != chunkGrid.end();
}

Terrain* ChunkManager::changeTerrain() {
    changeGridX = false;
    changeGridZ = false;
    currentTerrain = getTerrainAt(Camera.getCameraPosition());
}

Terrain* ChunkManager::getTerrainAt(const glm::vec3& position) {
    auto gridCoords = worldToGridCoords(position);
    auto it = chunkGrid.find(gridCoords);
    return (it != chunkGrid.end()) ? it->second->chunkTerrain : nullptr;
}

std::pair<int, int> ChunkManager::worldToGridCoords(const glm::vec3& worldPos) {
    int gridX = std::floor(worldPos.x / gridSize);
    int gridZ = std::floor(worldPos.z / gridSize);
    return {gridX, gridZ};  
}

std::pair<glm::vec3, glm::vec3> ChunkManager::gridToWorldCoords(std::pair<int, int> gridCoords) {
    glm::vec3 gridMin = glm::vec3(
        gridCoords.first * gridSize,
        100,
        gridCoords.second * gridSize
    );
    glm::vec3 gridMax = glm::vec3(
        gridCoords.first * gridSize + gridSize,
        100,
        gridCoords.second * gridSize + gridSize
    );

    return std::make_pair(gridMin, gridMax);
}

void ChunkManager::updateCurrentGrid() {
    // convert world coordinates to grid coordinates
    auto gridCoords = worldToGridCoords(Camera.getCameraPosition());
    // check if grid coordinates correspond to current grid coordinates
    if (gridCoords.first != currentGridX_CAMERA || gridCoords.second != currentGridZ_CAMERA) {
        currentGridX_CAMERA = gridCoords.first;
        currentGridZ_CAMERA = gridCoords.second;
        currentTerrain = chunkGrid[gridCoords]->chunkTerrain;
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

std::vector<TerrainTriangle*> ChunkManager::getWorldTriangles() {
    std::vector<TerrainTriangle*> result;
    for (const auto& [location, chunk] : chunkGrid) {
        std::vector<TerrainTriangle*> chunkTriangles = chunk->getChunkTerrainTriangles();
        result.insert(result.end(), chunkTriangles.begin(), chunkTriangles.end());
    }
    return result;
}

void ChunkManager::sendTerrainToRenderer() {
    static int chunkCount = 0;
    
    for (const auto& [pair, chunk] : chunkGrid) {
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
            chunk->chunkTerrain->getModel(),
            std::make_pair(std::string("model"), chunk->chunkTerrain->getModelMatrix()),
            std::make_pair(std::string("inverseTranspose"), chunk->chunkTerrain->getModel()->getInverseTranspose())
            );
    
    }
}