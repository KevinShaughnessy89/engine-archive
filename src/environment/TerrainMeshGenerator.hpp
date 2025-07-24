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
        : triangleCount(triangleCount), minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ) {}
};

class TerrainMeshGenerator {

    public:
        std::vector<ChunkData> chunkData;
        std::vector<glm::vec2> globalUVs;
        int triangleCount;
        bool useTriangleStrips = true;
        glm::vec2 worldMin = glm::vec2(0.0f, 0.0f);
        glm::vec2 worldMax = glm::vec2(1.0f, 1.0f);
        TerrainMeshGenerator(int triangleCount, bool useTriangleStrips = true);
        Terrain* createTerrain(HeightMapGenerator* heightMapGenerator, int gridSize, int minX, int maxX, int minZ, int maxZ, int triangleCount);
        Model* createModel(
            std::vector<TerrainTriangle*>& terrainTriangles, std::vector<glm::vec3>& vertices, 
            std::vector<std::vector<float>> heightMap, HeightMapGenerator* heightMapGenerator,
            int minX, int minZ, int maxX, int maxZ
        );
        void setWorldSize(const glm::vec2& min, const glm::vec2& max) {
            worldMin = min;
            worldMax = max;
        }
        std::vector<glm::vec3> generateVertices(std::vector<std::vector<float>> heightMap, HeightMapGenerator* heightMapGenerator, int minX, int maxX, int minZ, int maxZ);
        std::vector<unsigned int> generateStripIndices();
        std::vector<glm::vec3> calculateSmoothNormals(std::vector<TerrainTriangle*>& triangles);
        std::vector<unsigned int> generateQuadIndices();
        std::vector<glm::vec2> generateNormalizedUVs(std::vector<glm::vec3>& vertices);
        GLuint generateNormalMapTexture(std::vector<glm::vec3>& normalMap, int minX, int minZ, int maxX, int maxZ);
        std::vector<glm::vec3> generateNormalMap(std::vector<std::vector<float>> heightMap, HeightMapGenerator* heightMapGenerator, int minX, int minZ, int maxX, int maxZ);
        std::vector<glm::vec3> calculateTangents(
        const std::vector<unsigned int>& quadIndices, const std::vector<glm::vec3>& vertices, const  std::vector<glm::vec2>& uvCoordinates
        );
        std::vector<glm::vec3> calculateBitangents(
            const std::vector<glm::vec3>& tangents, std::vector<glm::vec3>& vertices, std::vector<unsigned int>& quadIndices, std::vector<glm::vec2>& uvCoordinates
        );
        std::vector<TerrainTriangle*> generateTerrainTriangles(std::vector<glm::vec3>& vertices);
        bool triangleContainsVertex(TerrainTriangle* searchTriangle, unsigned int index);
};