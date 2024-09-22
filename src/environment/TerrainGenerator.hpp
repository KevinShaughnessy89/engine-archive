#pragma once

#include "core/PrecompiledHeader.hpp"

class TerrainTriangle;
class TerrainMeshGenerator;
class HeightMapGenerator;
class Model;

class TerrainGenerator {

    public:
        TerrainGenerator(int minX, int maxX, int minZ, int maxZ, uint32_t seed);
        HeightMapGenerator* heightMapGenerator;
        TerrainMeshGenerator* meshGenerator;
        std::vector<TerrainTriangle*> triangles;
        std::vector<glm::vec3> vertices;
        std::vector<int> stripIndices;
        void generateVertices();
        void generateTriangles();
        Model* getModel();
        std::vector<TerrainTriangle*>& getTriangles() {
            return triangles;
        }
        
        int triangleCount = 150;
        int minX, maxX, minZ, maxZ;

};