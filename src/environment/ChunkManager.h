#pragma once

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class Terrain;

class Chunk {
    public:
        Chunk(int x, int z, int size);
        ~Chunk();

        void generate();
        void render();

        bool isGenerated() const;
        glm::vec2 getPosition() const;

    private:
        Terrain* chunkTerrain;
        int x;
        int z;
        int size;
        bool isGenerated;
};

class ChunkManager {
public:
    ChunkManager();
    ~ChunkManager();

    void updateChunks(const glm::vec3& cameraPosition);
    void render();

    Chunk* getChunk(int x, int z);
    void setNoiseSeed(int seed);

private:
    void loadChunk(int x, int z);
    void unloadDistantChunks(const glm::vec3& cameraPosition);
    std::pair<int, int> worldToChunkCoordinates(const glm::vec3& position) const;

    int chunkSize;
    int viewDistance;
    int noiseSeed;

    std::unordered_map<glm::vec2, Chunk*> chunks;
};

// Custom hash function for glm::vec2
namespace std {
    template<>
    struct hash<glm::vec2> {
        size_t operator()(const glm::vec2& v) const {
            return hash<int>()(v.x) ^ (hash<int>()(v.y) << 1);
        }
    };
}