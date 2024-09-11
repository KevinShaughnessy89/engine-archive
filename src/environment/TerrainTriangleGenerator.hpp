#pragma once

#include "core/PrecompiledHeader.hpp"

class TerrainTriangle;
class TerrainModelGenerator;
class HeightMapGenerator;

class TerrainTriangleGenerator {

    public:
        TerrainTriangleGenerator();
        HeightMapGenerator* heightMapGenerator;
        TerrainModelGenerator* modelGenerator;
        std::vector<TerrainTriangle*> triangles;
        std::vector<glm::vec3> vertices;
        std::vector<int> stripIndices;
        std::vector<TerrainTriangle*> generate(int minX, int maxX, int minZ, int maxZ, uint32_t seed);
        void generateVertices();
        void generateTriangleStripIndices();
        void generateTriangles();
        void generateTriangleModels();
        
        int triangleCount = 150;
        int minX, maxX, minZ, maxZ;

};