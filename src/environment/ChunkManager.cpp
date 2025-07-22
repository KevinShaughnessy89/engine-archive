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
    glm::vec3 cameraPosition = Camera.getCameraPosition();
    this->currentSeed = hash(static_cast<uint32_t>(cameraPosition.x) ^ (static_cast<uint32_t>(cameraPosition.z) << 16));
    std::cout << "Generated seed: " << currentSeed << std::endl;
}

void ChunkManager::init() {

    generateSeed();

    heightMapGenerator = new HeightMapGenerator();
    
    int minX = 0;
    int maxX = gridSize * 2;
    int minZ = 0;
    int maxZ = gridSize * 2;
    
    heightMapGenerator->generate(minX, minZ, maxX, maxZ, gridSize, currentSeed);
    
    terrainMeshGenerator = new TerrainMeshGenerator(150, true);

    // Calculate the grid coordinates of the chunk the camera is in
    float baseX = 0;
    float baseZ = 0;
    // float baseX = std::floor(Camera.getCameraPosition().x / gridSize) * gridSize;
    // float baseZ = std::floor(Camera.getCameraPosition().z / gridSize) * gridSize;
    // Load the four chunks around the camera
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
    currentTerrain = getTerrainAt(Camera.getCameraPosition());
    currentGridX_CAMERA = baseX;
    currentGridZ_CAMERA = baseZ;

    std::cout << "Initial four chunks loaded." << std::endl;

    sendTerrainToRenderer();
}

void ChunkManager::update() {

    // Handle case where player moves far enough that a new chunk must be created.
    // lookAhead();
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
    const float fanAngle = glm::radians(90.0f); // 90 degree fan
    const int numRays = 5; // Number of rays to cast in the fan

    for (int i = 0; i < numRays; ++i) {
        float angle = -fanAngle / 2 + (fanAngle / (numRays - 1)) * i;
        glm::vec3 rayDirection = glm::rotate(Camera.getCameraForward(), angle, glm::vec3(0, 1, 0));
        
        glm::vec3 endPoint = Camera.getCameraPosition() + rayDirection * viewDistance;
        
        // Check and load chunks along the ray
        for (float t = 0; t <= 1.0f; t += 0.25f) {
            glm::vec3 checkPoint = glm::mix(Camera.getCameraPosition(), endPoint, t);
            loadChunkAtPosition(checkPoint);
        }
    }

    sendTerrainToRenderer();
    std::cout << "Look ahead completed." << std::endl;
}

void ChunkManager::loadChunkAtPosition(const glm::vec3& position) {

    auto gridCoords = worldToGridCoords(position);
    if (!chunkExists({gridCoords.first, gridCoords.second})) {

        int minX = gridCoords.first * gridSize;
        int maxX = minX + gridSize;
        int minZ = gridCoords.second * gridSize;
        int maxZ = minZ + gridSize;

        Terrain* newTerrain = terrainMeshGenerator->createTerrain(heightMapGenerator, gridSize, minX, maxX, minZ, maxZ );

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
            std::make_pair(std::string("worldMin"), worldMin),
            std::make_pair(std::string("worldMax"), worldMax)
        );

        Display.getBatchRenderer().addModelUniforms(
            batchNumber,
            chunk->chunkTerrain->getModel(),
            std::make_pair(std::string("model"), chunk->chunkTerrain->getModelMatrix()),
            std::make_pair(std::string("inverseTranspose"), chunk->chunkTerrain->getModel()->getInverseTranspose())
            );

        Display.getBatchRenderer().addTextureUniforms(
            batchNumber,
            std::make_pair(std::string("biomeTexture"), heightMapGenerator->biomeMapGenerator.getBiomeTexture())
        );
    }
}