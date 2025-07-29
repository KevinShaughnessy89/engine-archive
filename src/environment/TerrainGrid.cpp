#include "TerrainGrid.hpp"
#include "environment/TerrainTriangle.hpp"
#include <algorithm>

TerrainGrid::TerrainGrid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax, 
                         std::vector<TerrainTriangle*>& triangles) :
    gridSize(gridSize),
    worldMin(worldMin),
    worldMax(worldMax) {
        width = worldMax.x - worldMin.x;
        depth = worldMax.y - worldMin.y;
        numCellsX = resolution;
        numCellsZ = resolution;

        float cellWidth = width / numCellsX;
        float cellDepth = depth / numCellsZ;

        grid.resize(numCellsX, std::vector<GridCell>(numCellsZ));
            
    for (int x = 0; x < numCellsX; ++x) {
        for (int z = 0; z < numCellsZ; ++z) {
            grid[x][z].maxCoord = worldMin + glm::vec2(x * cellWidth + cellWidth, z * cellDepth + cellDepth);
            grid[x][z].minCoord = worldMin + glm::vec2(x * cellWidth, z * cellDepth);
        }
    }

    for (const auto& triangle : triangles) {
        insertTriangle(triangle);
    }
    
}

void TerrainGrid::insertTriangle(TerrainTriangle* triangle) {

    // Convert world coordinates to grid indices
    float normalizedMinX = (triangle->min.x - worldMin.x) / (worldMax.x - worldMin.x);
    float normalizedMinZ = (triangle->min.z - worldMin.y) / (worldMax.y - worldMin.y);
    float normalizedMaxX = (triangle->max.x - worldMin.x) / (worldMax.x - worldMin.x);
    float normalizedMaxZ = (triangle->max.z - worldMin.y) / (worldMax.y - worldMin.y);

    int minGridX = static_cast<int>(normalizedMinX * numCellsX);
    int minGridZ = static_cast<int>(normalizedMinZ * numCellsZ);
    int maxGridX = static_cast<int>(normalizedMaxX * numCellsX);
    int maxGridZ = static_cast<int>(normalizedMaxX * numCellsZ);

    // Clamp grid indices to valid range
    minGridX = std::max(0, std::min(minGridX, (int)numCellsX - 1));
    minGridZ = std::max(0, std::min(minGridZ, (int)numCellsZ - 1));
    maxGridX = std::max(0, std::min(maxGridX, (int)numCellsX - 1));
    maxGridZ = std::max(0, std::min(maxGridZ, (int)numCellsZ - 1));

    // Insert triangle into grid cells
    for (int x = minGridX; x <= maxGridX; ++x) {
        for (int z = minGridZ; z <= maxGridZ; ++z) {
            grid[x][z].triangles.push_back(triangle);
        }
    }    
}

std::vector<TerrainTriangle*> TerrainGrid::getTrianglesInArea(const glm::vec2& lookMin, const glm::vec2& lookMax) {
    std::vector<TerrainTriangle*> result;
    std::unordered_set<TerrainTriangle*> uniqueTriangles;

    float normalizedMinX = (lookMin.x - worldMin.x) / (worldMax.x - worldMin.x);
    float normalizedMinZ = (lookMin.y - worldMin.y) / (worldMax.y - worldMin.y);
    float normalizedMaxX = (lookMax.x - worldMin.x) / (worldMax.x - worldMin.x);
    float normalizedMaxZ = (lookMax.y - worldMin.y) / (worldMax.y - worldMin.y);

    int minGridX = static_cast<int>(normalizedMinX * numCellsX);
    int minGridZ = static_cast<int>(normalizedMinZ * numCellsZ);
    int maxGridX = static_cast<int>(normalizedMaxX * numCellsX);
    int maxGridZ = static_cast<int>(normalizedMaxZ * numCellsZ);

    minGridX = std::max(0, std::min(minGridX, (int)numCellsX - 1));
    minGridZ = std::max(0, std::min(minGridZ, (int)numCellsZ - 1));
    maxGridX = std::max(0, std::min(maxGridX, (int)numCellsX - 1));
    maxGridZ = std::max(0, std::min(maxGridZ, (int)numCellsZ - 1));

    for (int x = minGridX; x <= maxGridX; ++x) {
        for (int y = minGridZ; y <= maxGridZ; ++y) {
            for (auto triangle : grid[x][y].triangles) {
                uniqueTriangles.insert(triangle);
            }
        }
    }

    result.reserve(uniqueTriangles.size());
    for (auto trianglePtr : uniqueTriangles) {
        result.push_back(trianglePtr);
    }

    return result;
}

std::vector<TerrainTriangle*> TerrainGrid::getGridTriangles() {
    std::vector<TerrainTriangle*> result;
    for (const auto& x : grid) {
        for (const auto& z : x) {
            result.insert(result.end(), z.triangles.begin(), z.triangles.end());
        }
    }
    return result;
}
