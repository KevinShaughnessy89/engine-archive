#pragma once

#include "rendering/Model.hpp"

class TerrainTriangle;
class Texture;
class Model;
class Terrain;
class HeightMapGenerator;

struct TerrainMeshData {
    std::vector<float> positions;
    std::vector<float> normals;
    std::vector<float> texCoords;
    std::vector<float> tangents;
    std::vector<float> bitangents;
    std::vector<unsigned int> indices;
    std::vector<Texture*> textures;
    std::vector<glm::vec3> normalMapData;
    std::vector<TerrainTriangle*> triangles;
};

struct ChunkData {
    int triangleCount; // Number of triangles per side (chunk resolution)
    int minX, maxX, minZ, maxZ;

    ChunkData(int triangleCount, int minX, int maxX, int minZ, int maxZ)
        : triangleCount(triangleCount), minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ) {}
};

class TerrainMeshGenerator {
public:
    std::vector<ChunkData> chunkData;
    int triangleCount;
    bool useTriangleStrips = true;
    uint32_t currentSeed = 0;
    glm::vec2 worldMin = glm::vec2(0.0f, 0.0f);
    glm::vec2 worldMax = glm::vec2(1.0f, 1.0f);

    // New member pointer for HeightMapGenerator
    HeightMapGenerator* heightMapGenerator = nullptr;

    TerrainMeshGenerator(int triangleCount, bool useTriangleStrips = true);

    Model* createModelFromMeshData(TerrainMeshData meshData);

    TerrainMeshData calculateMeshData(
        const std::vector<TerrainTriangle*>& terrainTriangles, 
        const std::vector<float>& vertices, 
        const std::vector<std::vector<float>>& heightMap,
        int minX, int minZ, int maxX, int maxZ
    );

    TerrainMeshData generateMeshData(int gridSize, int minX, int maxX, int minZ, int maxZ);

    void setWorldSize(const glm::vec2& min, const glm::vec2& max) {
        worldMin = min;
        worldMax = max;
    }

    void generateSeed();

    std::vector<float> generateVertices(
        const std::vector<std::vector<float>>& heightMap, 
        int minX, int maxX, int minZ, int maxZ
    );

    std::vector<unsigned int> generateStripIndices();
    std::vector<unsigned int> generateQuadIndices();
    std::vector<float> calculateSmoothNormals(const std::vector<TerrainTriangle*>& terrainTriangles);
    std::vector<float> generateNormalizedUVs(const std::vector<float>& vertices);

    std::vector<float> calculateTangents(
        const std::vector<unsigned int>& indices, 
        const std::vector<float>& vertices, 
        const std::vector<float>& uvs
    );

    std::vector<float> calculateBitangents(
        const std::vector<float>& tangents,
        const std::vector<float>& vertices,
        const std::vector<unsigned int>& indices,
        const std::vector<float>& uvs
    );

    std::vector<glm::vec3> generateNormalMap(
        const std::vector<std::vector<float>>& heightMap, 
        int minX, int minZ, int maxX, int maxZ
    );

    GLuint generateNormalMapTexture(
        const std::vector<glm::vec3>& normalMapData, 
        int minX, int minZ, int maxX, int maxZ
    );

    std::vector<TerrainTriangle*> generateTerrainTriangles(std::vector<float>& vertices);

    bool triangleContainsVertex(TerrainTriangle* searchTriangle, unsigned int index);
};