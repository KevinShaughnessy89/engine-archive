#pragma once

#include "environment/TerrainMeshGeneratorStructs.hpp"
#include "rendering/Model.hpp"

class TerrainTriangle;
class Texture;
class Model;
class Terrain;
class HeightMapGenerator;
class GlobalVertexPool;

class TerrainMeshGenerator {
   public:
    int triangleCount;
    bool useTriangleStrips = true;
    uint32_t currentSeed = 0;

    float worldMinX = std::numeric_limits<float>::infinity();
    float worldMaxX = -std::numeric_limits<float>::infinity();
    float worldMinZ = std::numeric_limits<float>::infinity();
    float worldMaxZ = -std::numeric_limits<float>::infinity();

    GlobalVertexPool& vertexPool;

    // New member pointer for HeightMapGenerator
    HeightMapGenerator* heightMapGenerator = nullptr;

    TerrainMeshGenerator(GlobalVertexPool& vertexPool, int triangleCount,
                         bool useTriangleStrips = true);

    Model* createModelFromMeshData(const TerrainMeshData& meshData);

    void generateMeshData(TerrainMeshData& meshData, int minX, int minZ, int maxX, int maxZ);

    void generateSeed();

    // Updated to in-place versions using TerrainMeshData
    void generateVertices(TerrainMeshData& data, int minX, int maxX, int minZ, int maxZ);
    void generateQuadIndices(TerrainMeshData& data, int minX, int minZ);
    std::vector<unsigned int>
    generateStripIndices();  // left as-is (if you want in-place, adjust later)

    void generateSmoothNormals(TerrainMeshData& data);
    void generateNormalizedUVs(TerrainMeshData& data);
    void generateTangents(TerrainMeshData& data);
    void generateBitangents(TerrainMeshData& data);
    void generateNormalMap(TerrainMeshData& data, int minX, int minZ, int maxX, int maxZ);

    GLuint generateNormalMapTexture(const std::vector<glm::vec3>& normalMapData, int minX, int minZ,
                                    int maxX, int maxZ);

    void generateTerrainTriangles(TerrainMeshData& data, int minX, int minZ, int maxX, int maxZ);

    bool triangleContainsVertex(TerrainTriangle* searchTriangle, unsigned int index);

    int getWorldMinX() { return worldMinX; }
    int getWorldMaxX() { return worldMaxX; }
    int getWorldMinZ() { return worldMinZ; }
    int getWorldMaxZ() { return worldMaxZ; }
};
