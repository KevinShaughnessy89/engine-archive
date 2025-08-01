#include "TerrainGrid.hpp"

#include <algorithm>

#include "environment/TerrainTriangle.hpp"

TerrainGrid::TerrainGrid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax,
                         std::vector<TerrainTriangle*>& triangles)
    : gridSize(gridSize), worldMin(worldMin), worldMax(worldMax) {
    width = worldMax.x - worldMin.x;
    depth = worldMax.y - worldMin.y;
    numCellsX = resolution;
    numCellsZ = resolution;

    float cellWidth = width / numCellsX;
    float cellDepth = depth / numCellsZ;

    grid.resize(numCellsX, std::vector<GridCell>(numCellsZ));

    for (int x = 0; x < numCellsX; ++x) {
        for (int z = 0; z < numCellsZ; ++z) {
            grid[x][z].maxCoord =
                worldMin + glm::vec2(x * cellWidth + cellWidth, z * cellDepth + cellDepth);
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

std::vector<TerrainTriangle*> TerrainGrid::getTrianglesFromAdjacentGrids(
    const glm::vec2& worldPos) {
    std::vector<TerrainTriangle*> result;
    std::unordered_set<TerrainTriangle*> uniqueTriangles;

    // Convert world position to grid coordinates
    float normalizedX = (worldPos.x - worldMin.x) / (worldMax.x - worldMin.x);
    float normalizedZ = (worldPos.y - worldMin.y) / (worldMax.y - worldMin.y);

    int centerGridX = static_cast<int>(normalizedX * numCellsX);
    int centerGridZ = static_cast<int>(normalizedZ * numCellsZ);

    // Clamp center grid coordinates
    centerGridX = std::max(0, std::min(centerGridX, (int)numCellsX - 1));
    centerGridZ = std::max(0, std::min(centerGridZ, (int)numCellsZ - 1));

    // Check 3x3 grid: center cell + 8 adjacent cells
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dz = -1; dz <= 1; ++dz) {
            int gridX = centerGridX + dx;
            int gridZ = centerGridZ + dz;

            // Skip if out of bounds
            if (gridX < 0 || gridX >= numCellsX || gridZ < 0 || gridZ >= numCellsZ) {
                continue;
            }

            // Add all triangles from this grid cell
            for (auto triangle : grid[gridX][gridZ].triangles) {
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

std::vector<TerrainTriangle*> TerrainGrid::getTrianglesInArea(const glm::vec2& lookMin,
                                                              const glm::vec2& lookMax) {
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
