#pragma once

class TerrainTriangle;
class Texture;
class Model;

class TerrainMeshGenerator {

    public:
        Model* terrainModel;
        int triangleCount;
        std::vector<TerrainTriangle*>& triangles;
        std::vector<glm::vec3>& vertices;
        std::vector<unsigned int> quadIndices;
        std::vector<unsigned int> stripIndices;
        std::vector<glm::vec3> tangents;
        std::vector<glm::vec3> bitangents;
        std::vector<glm::vec2> uvCoordinates;
        std::vector<glm::vec3> smoothNormals;
        TerrainMeshGenerator(std::vector<TerrainTriangle*>& triangles, std::vector<glm::vec3>& vertices, int triangleCount, bool useTriangleStrips = true);
        void createModel(bool useTriangleStrips = true);
        void generateVertexAttributes();
        void generateStripIndices();
        void calculateSmoothNormals() ;
        void generateQuadIndices();
        void generateTerrainUV();
        void calculateTangentsBitangents();
        glm::vec3 calculateSmoothNormal(TerrainTriangle* triangle, unsigned int index);
        void calculateSmoothNormalRecursive(
            unsigned int index, TerrainTriangle* triangle, glm::vec3& averageNormal, 
            std::unordered_set<TerrainTriangle*>& visitedTriangles
        );
        bool triangleContainsVertex(TerrainTriangle* searchTriangle, unsigned int index);
        Model* getModel() { return terrainModel; }
};