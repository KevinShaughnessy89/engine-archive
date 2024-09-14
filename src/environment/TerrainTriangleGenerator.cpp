#include "TerrainTriangleGenerator.hpp"
#include "environment/TerrainModelGenerator.hpp"
#include "collision/shapes/TerrainTriangle.hpp"
#include "environment/HeightMapGenerator.hpp"

TerrainTriangleGenerator::TerrainTriangleGenerator() {
    vertices.resize(triangleCount * triangleCount);
    stripIndices.resize(triangleCount * triangleCount);
    heightMapGenerator = new HeightMapGenerator;
}

std::vector<TerrainTriangle*> TerrainTriangleGenerator::generate(int minX, int maxX, int minZ, int maxZ, uint32_t seed) {
    heightMapGenerator->generate(minX, maxX, minZ, maxZ, seed);
    generateTriangleStripIndices();
    generateVertices();
    generateTriangles();
    modelGenerator = new TerrainModelGenerator(triangles, vertices, triangleCount);
    modelGenerator->createModels();
    this->minX = minX; this->maxX = maxZ; this->minZ = minZ; this->maxZ = maxZ;
    return triangles;
}

void TerrainTriangleGenerator::generateVertices() {

    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {
            float t_x = static_cast<float>(x) / (triangleCount - 1);
            float t_z = static_cast<float>(z) / (triangleCount - 1);
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            float posY = heightMapGenerator->heightMapAt(posX, posZ);
            glm::vec3 vertex = glm::vec3(posX, posY, posZ);
            vertices.push_back(vertex);
        }
    }
}

void TerrainTriangleGenerator::generateTriangleStripIndices() {

    for (int z = 0; z <= triangleCount - 1; z++) {
        if (z > 0) {
            stripIndices.push_back(z * triangleCount); // 150 - 300
        }
        for (int x = 0; x <= triangleCount; x++) {
            stripIndices.push_back((z * triangleCount + x));
            stripIndices.push_back(((z + 1) * triangleCount + x)); 
        }
        
        if (z < triangleCount - 2) { // start and end of each row have their own degen triangle
            stripIndices.push_back((z + 1) * triangleCount + (triangleCount - 1)); // 449

        }
    }
}

void TerrainTriangleGenerator::generateTriangles() {

    std::vector<std::vector<TerrainTriangle*>> triangleGrid((triangleCount - 1) * 2, std::vector<TerrainTriangle*>(triangleCount - 1));

    for (int z = 0; z < triangleCount - 1; z++) {
        for (int x = 0; x < triangleCount - 1; x++) {
            // First triangle of the quad
            TerrainTriangle* triangle1 = new TerrainTriangle(
                vertices[z * triangleCount + x],
                vertices[z * triangleCount + (x + 1)],
                vertices[(z + 1) * triangleCount + x],
                z * triangleCount + x,
                z * triangleCount + (x + 1),
                (z + 1) * triangleCount + x
            );
            triangles.push_back(triangle1);
            triangleGrid[z * 2][x] = triangle1;
            // Second triangle of the quad
            TerrainTriangle* triangle2 = new TerrainTriangle(
                vertices[z * triangleCount + (x + 1)],
                vertices[(z + 1) * triangleCount + (x + 1)],
                vertices[(z + 1) * triangleCount + x],
                z * triangleCount + (x + 1),
                (z + 1) * triangleCount + (x + 1),
                (z + 1) * triangleCount + x
            );
            triangles.push_back(triangle2);
            triangleGrid[z * 2 + 1][x] = triangle2;
        }
    }

    // Second pass: Establish connections
    for (int z = 0; z < (triangleCount - 1) * 2; z++) {
        for (int x = 0; x < triangleCount - 1; x++) {
            
            TerrainTriangle* currentTriangle = triangleGrid[z][x];
            // Connect to the triangle sharing the hypotenuse (always exists)
            currentTriangle->adjacentTriangles[0] = triangleGrid[z ^ 1][x];
            if (currentTriangle->adjacentTriangles[0]) {
            }
            // Connect to the triangle on the right (if it exists)
            if (x < triangleCount - 2) {
                currentTriangle->adjacentTriangles[1] = triangleGrid[z][x + 1];
                // std::cout << "triangle sharing right side: " << currentTriangle->adjacentTriangles[1]->index << std::endl;
            }

            int zAdjacent = (z % 2 == 0) ? z + 2 : z - 2;
        
            // Connect to the triangle above/below (if it exists)
            if (zAdjacent >= 0 && zAdjacent < (triangleCount - 1) * 2) {
                currentTriangle->adjacentTriangles[2] = triangleGrid[zAdjacent][x];
            }
            else {
                currentTriangle->adjacentTriangles[2] = nullptr;
            }
        }
    }

    // Clean up the temporary grid
    triangleGrid.clear();
}