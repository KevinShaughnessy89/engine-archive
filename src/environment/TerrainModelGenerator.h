#pragma once

class TerrainTriangle;

class TerrainTriangleGenerator {

    public:
        int terianglesPerGrid = 150;
        std::vector<TerrainTrianlge*>& triangles;
        std::vector<glm::vec3>& vertices;
        std::vector<int>& indices;
        std::vector<glm::vec3> tangents;
        std::vector<glm::vec3> bitangents;
        std::vector<Texture> terrainTextures;
        TerrainModelGenerator(std::vector<glm::vec3>& vertices, std::vector<TerrainTriangle*> triangles);
        std::vector<TerrainTriangle*> generateModelAttributes();
        std::vector<int> generateGridIndices();
        std::vector<glm::vec2> 
        generateTerrainUVs();
        void calculateTangentsBitangents();
        Texture addTexture(GLint id, std::string type, std::string path);
        glm::vec3 calculateSmoothNormal(Triangle* triangle, const int index);
        void calculateSmoothNormalRecursive(
            const int index, TerrainTriangle* triangle, glm::vec3& averageNormal, 
            std::unordered_set<TerrainTriangle*>& visitedTriangles
        );
        bool triangleContainsVertex(TerrainTriangle* searchTriangle, int index);
}