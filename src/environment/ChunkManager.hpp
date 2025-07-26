#pragma once

#include "core/PrecompiledHeader.hpp"
#include "environment/TerrainMeshGenerator.hpp"
#include "rendering/Model.hpp"
#include "environment/Terrain.hpp"
#include <future>
#include <atomic>
#include <mutex>

class ShaderProgram;
class TerrainTriangle;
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
    glm::ivec2 gridCoords;   // (chunkX, chunkZ)
    int minX = 0;
    int maxX = 0;
    int minZ = 0;
    int maxZ = 0;
    Terrain* terrain = nullptr;
    static constexpr int size = 32;
    int triangleCount = 150;
    bool isNew = true;
    TerrainMeshData meshData;

    Chunk(TerrainMeshData meshData, glm::ivec2 gridCoords, int minX, int maxX, int minZ, int maxZ)
        : meshData(meshData), gridCoords(gridCoords), minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ), terrain(terrain) {}


    std::vector<TerrainTriangle*> getTerrainTriangles();
    
    bool generateTerrain(TerrainMeshGenerator* meshGenerator) {
        Model* terrainModel = meshGenerator->createModelFromMeshData(meshData);
        this->terrain = new Terrain(
            terrainModel, meshData.triangles, size, gridCoords.x * size, gridCoords.x * size + size, gridCoords.y * size, gridCoords.y * size + size, triangleCount
        );

        if (terrainModel && terrain) return true;
        return false;
    }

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
            minZ + localCoordinates.z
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