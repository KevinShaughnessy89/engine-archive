#pragma once

class TerrainTriangle;
class Texture;
class Model;
class Terrain;
class HeightMapGenerator;

struct ChunkData {

    int triangleCount; // Number of triangles per side (chunk resolution)

    int minX, maxX, minZ, maxZ;

    ChunkData(int triangleCount, int minX, int maxX, int minZ, int maxZ)
        : triangleCount(triangleCount), minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ) {
            
        }
};

struct GlobalUVs {
    std::vector<glm::vec2> uvs;
    bool isDirty = false;

    GlobalUVs() = default;

    GlobalUVs(std::vector<glm::vec2> uvs)
        : uvs(std::move(uvs)) {}
}

class TerrainMeshGenerator {

    public:
        GlobalUVs globalUVs;
        std::vector<ChunkData> chunkData;
        int triangleCount;
        bool useTriangleStrips = true;
        std::vector<glm::vec2> globalUVs;
        glm::vec2 worldMin = glm::vec2(0.0f, 0.0f);
        glm::vec2 worldMax = glm::vec2(1.0f, 1.0f);
        TerrainMeshGenerator(int triangleCount, bool useTriangleStrips = true);
        Terrain* createTerrain(HeightMapGenerator* heightMapGenerator, int gridSize, int minX, int maxX, int minZ, int maxZ);
        Model* createModel(
            std::vector<TerrainTriangle*>& terrainTriangles, std::vector<glm::vec3>& vertices, HeightMapGenerator* heightMapGenerator, int minX, int minZ
        );
        std::vector<glm::vec3> generateVertices(HeightMapGenerator* heightMapGenerator, int minX, int maxX, int minZ, int maxZ);
        std::vector<unsigned int> generateStripIndices();
        std::vector<glm::vec3> calculateSmoothNormals(std::vector<TerrainTriangle*>& triangles);
        std::vector<unsigned int> generateQuadIndices();
        std::vector<glm::vec2> generateGlobalUVs(int gridSize);
        GLuint generateNormalMapTexture(std::vector<glm::vec3>& normalMap, int triangleCount);
        std::vector<glm::vec3> generateNormalMap(HeightMapGenerator* heightMapGenerator, int triangleCount, int minX, int minZ);
        std::vector<glm::vec3> calculateBitangents(
                    const std::vector<glm::vec3>& tangents, std::vector<glm::vec3>& vertices, std::vector<unsigned int>& quadIndices, std::vector<glm::vec2>& uvCoordinates
        );
        std::vector<glm::vec3> calculateTangents(std::vector<unsigned int>& quadIndices, const std::vector<glm::vec2>& uvCoordinates, std::vector<glm::vec3>& vertices);        std::vector<glm::vec3> calculateBitangents(const std::vector<glm::vec3>& tangents, std::vector<glm::vec3>& vertices, std::vector<unsigned int>& quadIndices);
        std::vector<TerrainTriangle*> generateTerrainTriangles(std::vector<glm::vec3>& vertices);
        bool triangleContainsVertex(TerrainTriangle* searchTriangle, unsigned int index);
};