#pragma once

#include <atomic>
#include <deque>
#include <future>
#include <mutex>

#include "core/PrecompiledHeader.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"

class ShaderProgram;
class TerrainTriangle;
class Terrain;
class TerrainMeshGenerator;
class TerrainGrid;
class HeightMapGenerator;

struct PairHash_1 {
    std::size_t operator()(const glm::ivec2& p) const {
        // Combine the hash of the first and second elements
        auto hash1 = std::hash<int>{}(p.x);
        auto hash2 = std::hash<int>{}(p.y);
        return hash1 ^ (hash2 << 1);
    }
};

struct ChunkTask {
    glm::ivec2 gridCoords = glm::ivec2(0);
    glm::vec2 closestCoords = glm::vec2(0.0f);

    ChunkTask(glm::ivec2 gridCoords, glm::vec2 closestCoords)
        : gridCoords(gridCoords), closestCoords(closestCoords) {}
};

struct Chunk {
    glm::ivec2 gridCoords;
    Terrain* terrain = nullptr;
    TerrainGrid* terrainGrid = nullptr;
    static constexpr int size = 2;
    int triangleCount = 16;
    bool isNew = true;
    int minX, maxX, minZ, maxZ;
    TerrainMeshData meshData;

    Chunk(TerrainMeshData meshData, TerrainGrid* terrainGrid, glm::ivec2 gridCoords)
        : meshData(meshData), gridCoords(gridCoords), terrainGrid(terrainGrid) {
        minX = gridCoords.x * size;
        maxX = gridCoords.x * size + size;
        minZ = gridCoords.y * size;
        maxZ = gridCoords.y * size + size;
    }

    std::vector<TerrainTriangle*> getTerrainTriangles();

    bool generateTerrain(TerrainMeshGenerator* meshGenerator);

    static glm::ivec2 worldToChunkIndex(glm::vec3 worldCoordinates) {
        return {static_cast<int>(std::floor(worldCoordinates.x / size)),
                static_cast<int>(std::floor(worldCoordinates.z / size))};
    }

    static glm::vec2 chunkIndexToWorldOrigin(int chunkX, int chunkZ) {
        return {chunkX * size, chunkZ * size};
    }

    glm::ivec2 worldToLocal(glm::vec3 worldCoordinates) {
        return {static_cast<int>(worldCoordinates.x - minX),
                static_cast<int>(worldCoordinates.z - minZ)};
    }

    glm::vec2 localToWorld(glm::vec3 localCoordinates) const {
        return {minX + localCoordinates.x, minX + localCoordinates.z};
    }

    std::string getKey() const {
        return std::to_string(gridCoords.x) + "," + std::to_string(gridCoords.y);
    }
};

class ChunkManager {
   public:
    ChunkManager() {}
    ~ChunkManager() = default;
    uint32_t currentSeed;
    void update();
    void init();
    void sendTerrainToRenderer(Chunk* chunk);
    void lookAhead();
    std::vector<TerrainTriangle*> getAdjacentGridTriangles(const glm::vec3 worldPosition);
    bool chunkExistsDeployed(const glm::ivec2& gridCoords);
    Terrain* getTerrainAt(const glm::vec3& position);
    Terrain* getCurrentTerrain();
    Chunk* getChunk(const glm::vec3& worldPosition);
    uint32_t hash(uint32_t x);
    bool checkGridFlags();
    std::vector<std::vector<float>> getHeightMap(glm::vec3 worldPosition);

    float getLoadingProgress() {
        if (totalChunksLoaded == 0)
            return 0.f;
        else
            return (float)totalChunksLoading / (float)totalChunksLoaded;
    }
    bool getIsLoading() { return isLoading; }

   private:
    Chunk* loadChunkAtPosition(const glm::ivec2& gridCoords);
    bool chunkExists(const glm::ivec2& gridCoords);
    void processTaskQueue();
    TerrainMeshGenerator* terrainMeshGenerator;
    std::vector<glm::vec2> globalUVs;

    int gridSize = 2;
    int lookUpRadius = 20;
    // Index based
    int triangleCount = 4;
    bool useTriangleStrips = false;
    bool isLoading = false;
    int totalChunksLoading = 0;
    int totalChunksLoaded = 0;

    Terrain* currentTerrain;

    std::vector<std::future<Chunk*>> futures;
    std::unordered_set<glm::ivec2, PairHash_1> processingChunks;

    glm::vec2 currentGridMax;
    glm::vec2 currentGridMin;

    std::unordered_map<glm::ivec2, Chunk*, PairHash_1> chunkGrid;
    std::deque<ChunkTask> taskQueue;
};