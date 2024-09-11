#include "Terrain.hpp"
#include "rendering/ShaderProgram.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/TerrainTriangle.hpp"
#include "environment/TerrainGrid.hpp"
#include "environment/TerrainTriangleGenerator.hpp"
#include "core/Core.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/Model.hpp"

Terrain::Terrain(int minX, int maxX, int minZ, int maxZ) 
    : minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ) {
        gridSize = minX - maxX;
}

void Terrain::init(uint32_t seed) {
    glm::vec3 cameraPosition = Camera.getCameraPosition();
    this->seed = hash(static_cast<uint32_t>(cameraPosition.x) ^ (static_cast<uint32_t>(cameraPosition.z) << 16));
    triangles = triangleGenerator->generate(minX, maxX, minZ, maxZ, seed);
    meshGrid = new TerrainGrid(gridSize, glm::vec2(minX, minZ), glm::vec2(maxX, maxZ), triangles);
}

uint32_t Terrain::hash(uint32_t x) {
    x ^= x >> 16;
    x *= 0x85ebca6b;
    x ^= x >> 13;
    x *= 0xc2b2ae35;
    x ^= x >> 16;
    return x;
}

void Terrain::render(ShaderProgram* shader) {
    // Set shader
    shader->use();
    // Set uniforms
    shader->setMat4("model", glm::mat4(1.0f));

    for (const auto& triangle : triangles) {
        triangle->triangleModel->Draw();
    }
}

float Terrain::getTerrainHeight(const glm::vec3& worldPosition, const TerrainTriangle* startTriangle) {
    std::queue<const TerrainTriangle*> triangleQueue;
    std::unordered_set<const TerrainTriangle*> visitedTriangles;
    
    triangleQueue.push(startTriangle);
    visitedTriangles.insert(startTriangle);

    while (!triangleQueue.empty()) {
        const TerrainTriangle* currentTriangle = triangleQueue.front();
        triangleQueue.pop();

        glm::vec3 barycentric = getBarycentricCoordinates(worldPosition, currentTriangle);
        
        if (currentTriangle->isPointInTriangleBarycentric(barycentric)) {
            return interpolateHeight(currentTriangle, barycentric);
        }


        for (int i = 0; i < 3; ++i) {
            const TerrainTriangle* adjacent = currentTriangle->adjacentTriangles[i];
            if (adjacent && visitedTriangles.find(adjacent) == visitedTriangles.end()) {
                triangleQueue.push(adjacent);
                visitedTriangles.insert(adjacent);
            }
        }
    }

    // No valid intersection found
    return std::numeric_limits<float>::lowest();
}

float Terrain::interpolateHeight(const TerrainTriangle* terrainTriangle, const glm::vec3& barycentric) const {
    float height = barycentric.x * terrainTriangle->terrainVertices[0].position.y +
            barycentric.y *  terrainTriangle->terrainVertices[1].position.y +
            barycentric.z *  terrainTriangle->terrainVertices[2].position.y;
    // std::cout << "interpolated height: " << height << std::endl;
    return height;
}

glm::vec3 Terrain::getBarycentricCoordinates(const glm::vec3& cameraPosition, const TerrainTriangle* triangle) {

    // Extract x and z coordinates for calculation
    float x = cameraPosition.x;
    float z = cameraPosition.z;
    float x1 = triangle->vertices[1].x;
    float z1 = triangle->vertices[1].z;
    float x2 =  triangle->vertices[2].x; 
    float z2 =  triangle->vertices[2].z;
    float x3 =  triangle->vertices[3].x;
    float z3 =  triangle->vertices[3].z;

    // Calculate barycentric coordinates
    float denominator = ((z2 - z3) * (x1 - x3) + (x3 - x2) * (z1 - z3));
     
    float u = ((z2 - z3) * (x - x3) + (x3 - x2) * (z - z3)) / denominator;
    float v = ((z3 - z1) * (x - x3) + (x1 - x3) * (z - z3)) / denominator;
    float w = 1.0f - u - v;

    glm::vec3 barycentricCoordinates = glm::vec3(u, v, w);

    return barycentricCoordinates;
}