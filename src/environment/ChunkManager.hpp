#pragma once

#include "core/PrecompiledHeader.hpp"
#include <future>

class Terrain;
class ShaderProgram;
class TerrainTriangle;
class HeightMapGenerator;
class TerrainMeshGenerator;

// Custom hash function for std::pair>int, int>
struct PairHash_1 {
    std::size_t operator()(const glm::ivec2& p) const {
        // Combine the hash of the first and second elements
        auto hash1 = std::hash<int>{}(p.x);
        auto hash2 = std::hash<int>{}(p.y);
        return hash1 ^ (hash2 << 1);
    }
};

struct Chunk {
    glm::ivec2 index;   // (chunkX, chunkZ)
    glm::vec3 origin;   // (worldX, worldZ)
    Terrain* terrain;
    static constexpr int size = 32;
    bool isNew = true;

    Chunk(Terrain* terrain, int chunkX, int chunkZ)
        : index(chunkX, chunkZ), origin(chunkX * size, 0, chunkZ * size), terrain(terrain) {}


    std::vector<TerrainTriangle*> getTerrainTriangles();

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
            static_cast<int>(worldCoordinates.x - origin.x),
            static_cast<int>(worldCoordinates.z - origin.z)
        };
    }

    glm::vec2 localToWorld(glm::vec3 localCoordinates) const {
        return {
            origin.x + localCoordinates.x,
            origin.z + localCoordinates.z
        };
    }

    std::string getKey() const {
        return std::to_string(index.x) + "," + std::to_string(index.y);
    }
};


class ChunkManager {
    public:
        ChunkManager() {}
        ~ChunkManager() = default;
        uint32_t currentSeed;
        void update();
        void init();
        void sendTerrainToRenderer();
        void lookAhead();
        void generateSeed();
        Terrain* changeTerrain();
        Terrain* getTerrainAt(const glm::vec3& position);
        Terrain* getCurrentTerrain();
        void updateCurrentGrid();
        uint32_t hash(uint32_t x);
        bool checkGridFlags();
    private:
        void loadChunkAtPosition(const glm::vec3& position);
        void unloadDistantChunks(const glm::vec3& cameraPosition);
        bool chunkExists(const glm::ivec2& gridCoords);
        HeightMapGenerator* heightMapGenerator;
        TerrainMeshGenerator* terrainMeshGenerator;
        std::vector<glm::vec2> globalUVs;

        int gridSize = 32;
        int lookUpRadius = 2; // Index based
        int triangleCount = 150;
        bool useTriangleStrips = false;
        // UPDATE THIS WHEN CHUNKS START GETTING ADDED DYNAMICALLY
        glm::vec2 worldMin = glm::vec2(0.0f, 0.0f);
        glm::vec2 worldMax = glm::vec2(gridSize * 2, gridSize * 2);
        float viewDistance = 12.0f;
        float offset = 1.0f;
        int currentGridX_CAMERA;
        int currentGridZ_CAMERA;
        Terrain* currentTerrain;
        bool changeGridX;
        bool changeGridZ;

        std::vector<std::future<void>> futures;
        std::unordered_set<glm::ivec2, PairHash_1> loadingChunks;


        glm::vec2 currentGridMax;
        glm::vec2 currentGridMin;

        std::unordered_map<glm::ivec2, Chunk*, PairHash_1> chunkGrid;
};