#pragma once

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class Terrain;
class ShaderProgram;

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
        Chunk(int minX, int minZ, int size);
        ~Chunk();

        void generate();
        void render(ShaderProgram* terrainShader);
        bool isGenerated();
        std::vector<TerrainTriangle*> getChunkTerrainTriangles();
        Terrain* chunkTerrain;
        int minX;
        int minZ;
        int size;
        bool generated;
};

class ChunkManager {
    public:
        ChunkManager() {};
        ~ChunkManager() = default;
        AABB* worldBounds;
        void update();
        void render(ShaderProgram* terrainShader);
        void init();
        void lookAhead();
        Terrain* changeTerrain();
        Terrain* getTerrainAt(const glm::vec3& position);
        Terrain* getCurrentTerrain();
        void updateCurrentGrid();
        bool checkGridFlags();
        std::vector<TerrainTriangle*> getWorldTriangles();
        std::pair<glm::vec3, glm::vec3> calculateWorldBounds();
        uint32_t hash(uint32_t x);
    private:
        void loadChunkAtPosition(const glm::vec3& position);
        void unloadDistantChunks(const glm::vec3& cameraPosition);
        bool chunkExists(const std::pair<int, int>& gridCoords);
        std::pair<int, int> worldToGridCoords(const glm::vec3& worldPos);

        int gridSize = 32;
        float viewDistance = 12.0f;
        float offset = 1.0f;
        int currentGridX_CAMERA;
        int currentGridZ_CAMERA;
        Terrain* currentTerrain;
        bool changeGridX;
        bool changeGridZ;
        uint32_t seed;

        glm::vec2 currentGridMax;
        glm::vec2 currentGridMin;

        std::unordered_map<std::pair<int, int>, Chunk*, PairHash_1> chunkGrid;
};