#pragma once

#include "core/PrecompiledHeader.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"
#include <future>
#include <atomic>
#include <mutex>
#include <deque>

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

    ChunkTask(glm::ivec2 gridCoords, glm::vec2 closestCoords) : gridCoords(gridCoords), closestCoords(closestCoords) {}
};

struct Chunk {
    glm::ivec2 gridCoords;
    Terrain* terrain = nullptr;
    TerrainGrid* terrainGrid = nullptr;
    static constexpr int size = 32;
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
        return {
            static_cast<int>(std::floor(worldCoordinates.x / size)),
            static_cast<int>(std::floor(worldCoordinates.z / size))
        };
    }

    static glm::vec2 chunkIndexToWorldOrigin(int chunkX, int chunkZ) {
        return {
            chunkX * size,
            chunkZ * size
        };
    }

    glm::ivec2 worldToLocal(glm::vec3 worldCoordinates) {
        return {
            static_cast<int>(worldCoordinates.x - minX),
            static_cast<int>(worldCoordinates.z - minZ)
        };
    }

    glm::vec2 localToWorld(glm::vec3 localCoordinates) const {
        return {
            minX + localCoordinates.x,
            minX + localCoordinates.z
        };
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
        Terrain* changeTerrain();
        Terrain* getTerrainAt(const glm::vec3& position);
        Terrain* getCurrentTerrain();
        void updateCurrentGrid();
        uint32_t hash(uint32_t x);
        bool checkGridFlags();
    private:
        Chunk* loadChunkAtPosition(const glm::ivec2& gridCoords);
        bool chunkExists(const glm::ivec2& gridCoords);
        void processTaskQueue();
        TerrainMeshGenerator* terrainMeshGenerator;
        std::vector<glm::vec2> globalUVs;

        int gridSize = 32;
        int lookUpRadius = 2;
         // Index based
        int triangleCount = 150;
        bool useTriangleStrips = false;
        int currentGridX_CAMERA;
        int currentGridZ_CAMERA;
        Terrain* currentTerrain;
        bool changeGridX;
        bool changeGridZ;

        std::vector<std::future<Chunk*>> futures;
        std::unordered_set<glm::ivec2, PairHash_1> processingChunks;

        glm::vec2 currentGridMax;
        glm::vec2 currentGridMin;

        std::unordered_map<glm::ivec2, Chunk*, PairHash_1> chunkGrid;
        std::deque<ChunkTask> taskQueue;
};