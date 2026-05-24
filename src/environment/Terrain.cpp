#include "core/PrecompiledHeader.hpp"
#include "Terrain.hpp"

#include "collision/ContactResolver.hpp"
#include "core/Core.hpp"
#include "environment/BiomeMapGenerator.hpp"
#include "environment/TerrainGrid.hpp"
#include "environment/TerrainTriangle.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/Mesh.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"

Terrain::Terrain(Model* terrainModel, std::vector<TerrainTriangle*> triangles,
                 TerrainGrid* triangleGrid, int gridSize, int minX, int maxX, int minZ, int maxZ,
                 uint32_t currentSeed, int triangleCount)
    : triangles(triangles),
      triangleGrid(triangleGrid),
      minX(minX),
      maxX(maxX),
      minZ(minZ),
      maxZ(maxZ),
      currentSeed(currentSeed) {
    this->shouldRender = true;
    this->model = terrainModel;
}

std::pair<const TerrainTriangle*, float> Terrain::getTerrainHeight(
    const glm::vec3& worldPosition, const TerrainTriangle* startTriangle) {
    std::queue<const TerrainTriangle*> triangleQueue;
    std::unordered_set<const TerrainTriangle*> visitedTriangles;

    triangleQueue.push(startTriangle);
    visitedTriangles.insert(startTriangle);

    int iterations = 0;

    while (!triangleQueue.empty() && iterations < 10) {
        const TerrainTriangle* currentTriangle = triangleQueue.front();
        triangleQueue.pop();
        iterations++;

        glm::vec3 barycentric =
            TriangleGeometry::worldToBarycentric(currentTriangle, worldPosition);

        if (TriangleGeometry::isPointInTriangleBarycentric(currentTriangle, barycentric)) {
            auto result =
                std::make_pair(currentTriangle, interpolateHeight(currentTriangle, barycentric));
            // std::cout << "WorldPos: " << worldPosition << std::endl;
            // std::cout << "hieght: " << result.second << std::endl;
            // std::cout << "Triangle vertices: " << std::endl;
            // std::cout << currentTriangle->vertices[0] << std::endl;
            // std::cout << currentTriangle->vertices[1] << std::endl;
            // std::cout << currentTriangle->vertices[2] << std::endl;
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
    return std::make_pair(nullptr, 0.f);
}

float Terrain::interpolateHeight(const TerrainTriangle* terrainTriangle,
                                 const glm::vec3& barycentric) const {
    float height = barycentric.x * terrainTriangle->vertices[0].y +
                   barycentric.y * terrainTriangle->vertices[1].y +
                   barycentric.z * terrainTriangle->vertices[2].y;
    std::cout << "interpolated height: " << height << std::endl;
    return height;
}

glm::mat4 Terrain::getModelMatrix() {
    return model->modelMatrix;
}

Model* Terrain::getModel() {
    return model;
}
