#pragma once

class TerrainTriangle;
class Texture;

class TerrainModelGenerator {

    public:
        int triangleCount;
        std::vector<TerrainTriangle*>& triangles;
        std::vector<glm::vec3>& vertices;
        std::vector<unsigned int> quadIndices;
        std::vector<glm::vec3> tangents;
        std::vector<glm::vec3> bitangents;
        std::vector<Texture*> terrainTextures;
        std::vector<glm::vec2> uvCoordinates;
        TerrainModelGenerator(std::vector<TerrainTriangle*>& triangles, std::vector<glm::vec3>& vertices, int triangleCount);
        void createModels();
        std::vector<TerrainTriangle*> generateModelAttributes();
        void calculateSmoothNormals() ;
        std::vector<unsigned int> generateQuadIndices();
        void generateTerrainUV();
        void calculateTangentsBitangents();
        glm::vec3 calculateSmoothNormal(TerrainTriangle* triangle, unsigned int index);
        void calculateSmoothNormalRecursive(
            unsigned int index, TerrainTriangle* triangle, glm::vec3& averageNormal, 
            std::unordered_set<TerrainTriangle*>& visitedTriangles
        );
        bool triangleContainsVertex(TerrainTriangle* searchTriangle, unsigned int index);
};