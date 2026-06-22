#include "core/PrecompiledHeader.hpp"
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

    int cellWidth = width / numCellsX;
    int cellDepth = depth / numCellsZ;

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

    int minGridX = std::min(static_cast<int>(normalizedMinX * numCellsX), numCellsX - 1);
    int minGridZ = std::min(static_cast<int>(normalizedMinZ * numCellsZ), numCellsZ - 1);
    int maxGridX = std::min(static_cast<int>(normalizedMaxX * numCellsX), numCellsX - 1);
    int maxGridZ = std::min(static_cast<int>(normalizedMaxZ * numCellsZ), numCellsZ - 1);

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
    const glm::vec3& worldPos) {
    std::vector<TerrainTriangle*> result;
    std::unordered_set<TerrainTriangle*> uniqueTriangles;

    // Min/max grid index trackers
    int minX = std::numeric_limits<int>::max();
    int maxX = std::numeric_limits<int>::min();
    int minZ = std::numeric_limits<int>::max();
    int maxZ = std::numeric_limits<int>::min();

    // Convert world position to grid coordinates
    float normalizedX = (worldPos.x - worldMin.x) / (worldMax.x - worldMin.x);
    float normalizedZ = (worldPos.z - worldMin.y) / (worldMax.y - worldMin.y);
   
    int centerGridX =
        std::min(static_cast<int>(normalizedX * numCellsX), static_cast<int>(numCellsX) - 1);
    int centerGridZ =
        std::min(static_cast<int>(normalizedZ * numCellsZ), static_cast<int>(numCellsZ) - 1);

    centerGridX = std::max(0, centerGridX);
    centerGridZ = std::max(0, centerGridZ);

    for (int dx = -2; dx <= 2; ++dx) {
        for (int dz = -2; dz <= 2; ++dz) {
            int gridX = centerGridX + dx;
            int gridZ = centerGridZ + dz;

            // Skip if out of bounds
            if (gridX < 0 || gridX >= numCellsX || gridZ < 0 || gridZ >= numCellsZ) {
                continue;
            }

            // Only update min/max if there are triangles
            if (!grid[gridX][gridZ].triangles.empty()) {
                minX = std::min(minX, gridX);
                maxX = std::max(maxX, gridX);
                minZ = std::min(minZ, gridZ);
                maxZ = std::max(maxZ, gridZ);
            }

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
