#pragma once
#include "TerrainConfig.hpp"
#include "collision/CollisionAliases.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"
#include "entt-main/src/entt/entt.hpp"

class CollisionObject;

struct GridCell {
    glm::vec2 minCoord;
    glm::vec2 maxCoord;
    std::vector<entt::entity> objects;
};

class CollisionShapeGrid {
   public:
    std::vector<std::vector<GridCell>> grid;
    int gridSize;
    glm::vec2 worldMin, worldMax;
    int numCellsX, numCellsZ;
    glm::vec2 globalMax, globalMin;
    int width, depth;
    int resolution = TerrainConfig::gridResolution;

    CollisionShapeGrid() = default;

    CollisionShapeGrid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax,
                       std::vector<entt::entity> objects);
    void insertObject(entt::entity object);
    std::vector<entt::entity> getObjectsInArea(const glm::vec2& worldMin,
                                               const glm::vec2& worldMax);
    std::vector<entt::entity> getGridObjects();
    std::vector<entt::entity> getAdjacentObjects(const glm::vec3& worldPos);
};
