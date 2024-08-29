#include "ChunkManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/environment/Terrain.h"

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

void ChunkManager::render(ShaderProgram* terrainShader) {
    for (auto it = chunkGrid.begin(); it != chunkGrid.end(); it++) {
        if ((*it).second->isGenerated()) {
            (*it).second->render(terrainShader);
        }
    }
}

void ChunkManager::init(const glm::vec3& cameraPosition) {

    seed = hash(static_cast<uint32_t>(cameraPosition.x) ^ (static_cast<uint32_t>(cameraPosition.z) << 16));
    Terrain::setSeed(seed);
    Terrain::initPermutationTable();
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

    currentGridX_CAMERA = baseX;
    currentGridZ_CAMERA = baseZ;

    std::cout << "Initial four chunks loaded." << std::endl;
}

void ChunkManager::update(const glm::vec3& cameraPosition, const glm::vec3& cameraForward) {

    // Handle case where player moves far enough that a new chunk must be created.
    lookAhead(cameraPosition, cameraForward);
    updateCurrentGrid(cameraPosition);
    // delete distant chunks

}

void ChunkManager::lookAhead(const glm::vec3& cameraPosition, const glm::vec3& cameraForward) {
    const float fanAngle = glm::radians(90.0f); // 90 degree fan
    const int numRays = 5; // Number of rays to cast in the fan

    for (int i = 0; i < numRays; ++i) {
        float angle = -fanAngle / 2 + (fanAngle / (numRays - 1)) * i;
        glm::vec3 rayDirection = glm::rotate(cameraForward, angle, glm::vec3(0, 1, 0));
        
        glm::vec3 endPoint = cameraPosition + rayDirection * viewDistance;
        
        // Check and load chunks along the ray
        for (float t = 0; t <= 1.0f; t += 0.25f) {
            glm::vec3 checkPoint = glm::mix(cameraPosition, endPoint, t);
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

Terrain* ChunkManager::changeTerrain(const glm::vec3& cameraPosition) {
    changeGridX = false;
    changeGridZ = false;
    return getCurrentTerrain(cameraPosition);
}

Terrain* ChunkManager::getCurrentTerrain(const glm::vec3& cameraPosition) {
    auto gridCoords = worldToGridCoords(cameraPosition);
    auto it = chunkGrid.find(gridCoords);
    return (it != chunkGrid.end()) ? it->second->chunkTerrain : nullptr;
}

std::pair<int, int> ChunkManager::worldToGridCoords(const glm::vec3& worldPos) {
    int gridX = std::floor(worldPos.x / gridSize);
    int gridZ = std::floor(worldPos.z / gridSize);
    return {gridX, gridZ};  
}

void ChunkManager::updateCurrentGrid(const glm::vec3& cameraPosition) {
    // convert world coordinates to grid coordinates
    auto gridCoords = worldToGridCoords(cameraPosition);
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