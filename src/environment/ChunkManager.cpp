#include "ChunkManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/environment/Terrain.h"
#include "/home/kevinshaughnessy89/engine/src/Core.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/CameraManager.h"

Chunk::Chunk(int minX, int minZ, int size) : minX(minX), minZ(minZ), size(size), generated(false) {}

void Chunk::generate() {
    chunkTerrain = new Terrain(minX, minX + size, minZ, minZ + size, 1);
    std::cout << "creating chunk minX: " << minX << " maxX: " << minX + size << " minZ: " << minZ << " maxZ: " << minZ + size << std::endl;
    chunkTerrain->init("/home/kevinshaughnessy89/engine/assets/terrain/grass.jpg");
    generated = true;
}

void Chunk::render(ShaderProgram* terrainShader) {
    chunkTerrain->render(terrainShader);
}

bool Chunk::isGenerated() {
    return generated;
}

std::vector<TerrainTriangle*> Chunk::getChunkTerrainTriangles() {
    std::vector<TerrainTriangle*> result = chunkTerrain->getGridTriangles();
    return result;
}

void ChunkManager::render(ShaderProgram* terrainShader) {
    for (auto it = chunkGrid.begin(); it != chunkGrid.end(); it++) {
        if ((*it).second->isGenerated()) {
            (*it).second->render(terrainShader);
        }
    }
}

void ChunkManager::init() {

    glm::vec3 cameraPosition = Camera.getCameraPosition();
    seed = hash(static_cast<uint32_t>(cameraPosition.x) ^ (static_cast<uint32_t>(cameraPosition.z) << 16));
    Terrain::setSeed(seed);
    Terrain::initPermutationTable();
    Terrain::setChunkSize(gridSize);
    // Calculate the grid coordinates of the chunk the camera is in
    float baseX = std::floor(cameraPosition.x / gridSize) * gridSize;
    float baseZ = std::floor(cameraPosition.z / gridSize) * gridSize;
    std::cout << "init ChunkManager..." << "\nseed: " << seed << "\ncameraPosition: " << glm::to_string(cameraPosition) << std::endl;
    // Load the four chunks around the camera
    for (int xOffset = 0; xOffset <= 1; ++xOffset) {
        for (int zOffset = 0; zOffset <= 1; ++zOffset) {
            glm::vec3 chunkPosition(
                baseX + (xOffset * gridSize),
                cameraPosition.y,
                baseZ + (zOffset * gridSize)
            );
            loadChunkAtPosition(chunkPosition);
        }
    }
    currentTerrain = getTerrainAt(cameraPosition);
    currentGridX_CAMERA = baseX;
    currentGridZ_CAMERA = baseZ;

    std::cout << "Initial four chunks loaded." << std::endl;
}

void ChunkManager::update() {

    // Handle case where player moves far enough that a new chunk must be created.
    lookAhead();
    updateCurrentGrid();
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
}

void ChunkManager::loadChunkAtPosition(const glm::vec3& position) {

    auto gridCoords = worldToGridCoords(position);
    if (!chunkExists({gridCoords.first, gridCoords.second})) {
        Chunk* newChunk = new Chunk(position.x, position.z, gridSize);
        newChunk->generate();
        chunkGrid[{gridCoords.first, gridCoords.second}] = newChunk;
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

uint32_t ChunkManager::hash(uint32_t x) {
    x ^= x >> 16;
    x *= 0x85ebca6b;
    x ^= x >> 13;
    x *= 0xc2b2ae35;
    x ^= x >> 16;
    return x;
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

