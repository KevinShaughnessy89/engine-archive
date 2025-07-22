#pragma once

class TerrainTriangle;
class Texture;
class Model;
class Terrain;
class HeightMapGenerator;

class TerrainMeshGenerator {

    public:
        int triangleCount;
        bool useTriangleStrips = true;
        TerrainMeshGenerator(int triangleCount, bool useTriangleStrips = true);
        Terrain* createTerrain(HeightMapGenerator* heightMapGenerator, int gridSize, int minX, int maxX, int minZ, int maxZ);
        Model* createModel(std::vector<TerrainTriangle*>& terrainTriangles, std::vector<glm::vec3>& vertices);
        std::vector<glm::vec3> generateVertices(HeightMapGenerator* heightMapGenerator, int minX, int maxX, int minZ, int maxZ);
        std::vector<unsigned int> generateStripIndices();
        std::vector<glm::vec3> calculateSmoothNormals(std::vector<TerrainTriangle*>& triangles);
        std::vector<unsigned int> generateQuadIndices();
        std::vector<glm::vec2> generateTerrainUV();
        std::vector<glm::vec3> calculateBitangents(
            const std::vector<glm::vec3>& tangents, std::vector<glm::vec3>& vertices, std::vector<unsigned int>& quadIndices, std::vector<glm::vec2>& uvCoordinates
        );
        std::vector<glm::vec3> calculateTangents(std::vector<unsigned int>& quadIndices, const std::vector<glm::vec2>& uvCoordinates, std::vector<glm::vec3>& vertices);        std::vector<glm::vec3> calculateBitangents(const std::vector<glm::vec3>& tangents, std::vector<glm::vec3>& vertices, std::vector<unsigned int>& quadIndices);
        std::vector<TerrainTriangle*> generateTerrainTriangles(std::vector<glm::vec3>& vertices);
        glm::vec3 calculateSmoothNormal(TerrainTriangle* triangle, unsigned int index);
        void calculateSmoothNormalRecursive(
            unsigned int index, TerrainTriangle* triangle, glm::vec3& averageNormal, 
            std::unordered_set<TerrainTriangle*>& visitedTriangles
        );
        bool triangleContainsVertex(TerrainTriangle* searchTriangle, unsigned int index);
};