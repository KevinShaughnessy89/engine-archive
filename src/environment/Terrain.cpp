#include "Terrain.hpp"
#include "rendering/ShaderProgram.hpp"
#include "collision/ContactResolver.hpp"
#include "environment/TerrainTriangle.hpp"
#include "environment/TerrainGrid.hpp"
#include "environment/TerrainGenerator.hpp"
#include "core/Core.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/Model.hpp"
#include "rendering/Mesh.hpp"

Terrain::Terrain(int minX, int maxX, int minZ, int maxZ, uint32_t seed)
    : minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ),
      terrainGenerator(new TerrainGenerator(minX, maxX, minZ, maxZ, seed)),
      terrainModel(terrainGenerator->getModel()),
      triangles(terrainGenerator->getTriangles())  // Now this is safe
{
    gridSize = maxX - minX;
    triangleGrid = new TerrainGrid(gridSize, glm::vec2(minX, minZ), glm::vec2(maxX, maxZ), triangles);
}

void Terrain::init(uint32_t seed) {

    // terrainGenerator = new TerrainGenerator();
    // terrainGenerator->generate(minX, maxX, minZ, maxZ, seed);

    // triangles = terrainGenerator->getTriangles();
    // terrainModel = terrainGenerator->getMesh();
    // triangleGrid = new TerrainGrid(gridSize, glm::vec2(minX, minZ), glm::vec2(maxX, maxZ), triangles);
}

float Terrain::getTerrainHeight(const glm::vec3& worldPosition, const TerrainTriangle* startTriangle) {
    std::queue<const TerrainTriangle*> triangleQueue;
    std::unordered_set<const TerrainTriangle*> visitedTriangles;
    
    triangleQueue.push(startTriangle);
    visitedTriangles.insert(startTriangle);

    while (!triangleQueue.empty()) {
        const TerrainTriangle* currentTriangle = triangleQueue.front();
        triangleQueue.pop();

        glm::vec3 barycentric = TriangleGeometry::worldToBarycentric(currentTriangle, worldPosition);
        
        if (TriangleGeometry::isPointInTriangleBarycentric(currentTriangle, barycentric)) {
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
    float height = barycentric.x * terrainTriangle->vertices[0].y +
            barycentric.y *  terrainTriangle->vertices[1].y +
            barycentric.z *  terrainTriangle->vertices[2].y;
    // std::cout << "interpolated height: " << height << std::endl;
    return height;
}

glm::mat4 Terrain::getModelMatrix() { 
    return terrainModel->modelMatrix; 
}

Model* Terrain::getModel() {
    return terrainModel; 
}