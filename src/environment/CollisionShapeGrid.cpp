#include "CollisionShapeGrid.hpp"

#include <algorithm>

#include "components/collision/ShapeData.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/EnvironmentState.hpp"

CollisionShapeGrid::CollisionShapeGrid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax,
                                       std::vector<entt::entity> objects)
    : gridSize(gridSize), worldMin(worldMin), worldMax(worldMax) {
    width = EnvironmentState::worldMax.x - EnvironmentState::worldMin.x;
    depth = EnvironmentState::worldMax.y - EnvironmentState::worldMin.y;
    numCellsX = resolution;
    numCellsZ = resolution;

    int cellWidth = width / numCellsX;
    int cellDepth = depth / numCellsZ;

    grid.clear();
    grid.resize(numCellsX);

    for (auto& row : grid) {
        row.resize(numCellsZ);
    }

    for (int x = 0; x < numCellsX; ++x) {
        for (int z = 0; z < numCellsZ; ++z) {
            grid[x][z].maxCoord =
                worldMin + glm::vec2(x * cellWidth + cellWidth, z * cellDepth + cellDepth);
            grid[x][z].minCoord = worldMin + glm::vec2(x * cellWidth, z * cellDepth);
        }
    }

    for (auto& object : objects) {
        insertObject(object);
    }
}

void CollisionShapeGrid::insertObject(entt::entity object) {
    ShapeData& shapeData = Registry.get<ShapeData>(object);

    std::visit(
        [&](auto& data) {
            float normalizedMinX = (data.min.x - EnvironmentState::worldMin.x) /
                                   (EnvironmentState::worldMax.x - EnvironmentState::worldMin.x);
            float normalizedMinZ = (data.min.z - EnvironmentState::worldMin.y) /
                                   (EnvironmentState::worldMax.y - EnvironmentState::worldMin.y);
            float normalizedMaxX = (data.max.x - EnvironmentState::worldMin.x) /
                                   (EnvironmentState::worldMax.x - EnvironmentState::worldMin.x);
            float normalizedMaxZ = (data.max.z - EnvironmentState::worldMin.y) /
                                   (EnvironmentState::worldMax.y - EnvironmentState::worldMin.y);

            int minGridX = std::min(static_cast<int>(normalizedMinX * numCellsX), numCellsX - 1);
            int minGridZ = std::min(static_cast<int>(normalizedMinZ * numCellsZ), numCellsZ - 1);
            int maxGridX = std::min(static_cast<int>(normalizedMaxX * numCellsX), numCellsX - 1);
            int maxGridZ = std::min(static_cast<int>(normalizedMaxZ * numCellsZ), numCellsZ - 1);

            minGridX = std::max(0, std::min(minGridX, (int)numCellsX - 1));
            minGridZ = std::max(0, std::min(minGridZ, (int)numCellsZ - 1));
            maxGridX = std::max(0, std::min(maxGridX, (int)numCellsX - 1));
            maxGridZ = std::max(0, std::min(maxGridZ, (int)numCellsZ - 1));

            for (int x = minGridX; x <= maxGridX; ++x) {
                for (int z = minGridZ; z <= maxGridZ; ++z) {
                    grid[x][z].objects.push_back(object);
                }
            }
        },
        shapeData.data);
}

std::vector<entt::entity> CollisionShapeGrid::getAdjacentObjects(const glm::vec3& worldPos) {
    std::vector<entt::entity> result;

    float normalizedX = (worldPos.x - EnvironmentState::worldMin.x) /
                        (EnvironmentState::worldMax.x - EnvironmentState::worldMin.x);
    float normalizedZ = (worldPos.z - EnvironmentState::worldMin.y) /
                        (EnvironmentState::worldMax.y - EnvironmentState::worldMin.y);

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

            if (gridX < 0 || gridX >= numCellsX || gridZ < 0 || gridZ >= numCellsZ) {
                continue;
            }

            for (auto& object : grid[gridX][gridZ].objects) {
                result.push_back(object);
            }
        }
    }

    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());

    return result;
}

std::vector<entt::entity> CollisionShapeGrid::getObjectsInArea(const glm::vec2& lookMin,
                                                               const glm::vec2& lookMax) {
    std::vector<entt::entity> result;
    std::unordered_set<entt::entity> uniqueObjects;

    float normalizedMinX = (lookMin.x - EnvironmentState::worldMin.x) /
                           (EnvironmentState::worldMax.x - EnvironmentState::worldMin.x);
    float normalizedMinZ = (lookMin.y - EnvironmentState::worldMin.y) /
                           (EnvironmentState::worldMax.y - EnvironmentState::worldMin.y);
    float normalizedMaxX = (lookMax.x - EnvironmentState::worldMin.x) /
                           (EnvironmentState::worldMax.x - EnvironmentState::worldMin.x);
    float normalizedMaxZ = (lookMax.y - EnvironmentState::worldMin.y) /
                           (EnvironmentState::worldMax.y - EnvironmentState::worldMin.y);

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
            for (auto object : grid[x][y].objects) {
                uniqueObjects.insert(object);
            }
        }
    }

    result.reserve(uniqueObjects.size());
    for (auto objectPtr : uniqueObjects) {
        result.push_back(objectPtr);
    }

    return result;
}

std::vector<entt::entity> CollisionShapeGrid::getGridObjects() {
    std::vector<entt::entity> result;
    for (const auto& x : grid) {
        for (const auto& z : x) {
            result.insert(result.end(), z.objects.begin(), z.objects.end());
        }
    }
    return result;
}