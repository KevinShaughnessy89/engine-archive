#pragma once

#include "core/PrecompiledHeader.hpp"

class Terrain;
class ShaderProgram;
class TerrainTriangle;
class HeightMapGenerator;
class TerrainMeshGenerator;

// Custom hash function for std::pair>int, int>
struct PairHash_1 {
    std::size_t operator()(const std::pair<int, int>& p) const {
        // Combine the hash of the first and second elements
        auto hash1 = std::hash<int>{}(p.first);
        auto hash2 = std::hash<int>{}(p.second);
        return hash1 ^ (hash2 << 1);
    }
};

class Chunk {
    public:
        Chunk(Terrain* terrain, int minX, int minZ, int gridSize);
        ~Chunk();

        std::vector<TerrainTriangle*> getChunkTerrainTriangles();
        Terrain* chunkTerrain;
        int minX;
        int minZ;
        int gridSize;
        bool generated;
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
        std::vector<TerrainTriangle*> getWorldTriangles();
        std::pair<glm::vec3, glm::vec3> calculateWorldBounds();
    private:
        void loadChunkAtPosition(const glm::vec3& position);
        void unloadDistantChunks(const glm::vec3& cameraPosition);
        bool chunkExists(const std::pair<int, int>& gridCoords);
        std::pair<int, int> worldToGridCoords(const glm::vec3& worldPos);
        std::pair<glm::vec3, glm::vec3> gridToWorldCoords(std::pair<int, int> gridCoords);
        HeightMapGenerator* heightMapGenerator;
        TerrainMeshGenerator* terrainMeshGenerator;
        std::vector<glm::vec2> globalUVs;

        int gridSize = 256;
        float trianglesPerUnitArea = 0.0009f; // Adjust this value as needed
        int triangleCount = static_cast<int>(pow(gridSize, 2) * trianglesPerUnitArea);
        bool useTriangleStrips = true;
        // UPDATE THIS WHEN CHUNKS START GETTING ADDED DYNAMICALLY
        glm::vec2 worldMin = glm::vec2(0.0f, 0.0f);
        glm::vec2 worldMax = glm::vec2(gridSize, gridSize);
        float viewDistance = 12.0f;
        float offset = 1.0f;
        int currentGridX_CAMERA;
        int currentGridZ_CAMERA;
        Terrain* currentTerrain;
        bool changeGridX;
        bool changeGridZ;

        glm::vec2 currentGridMax;
        glm::vec2 currentGridMin;

        std::unordered_map<std::pair<int, int>, Chunk*, PairHash_1> chunkGrid;
};