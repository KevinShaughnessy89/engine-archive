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
    glm::vec2 gridMin, gridMax;
    int numCellsX, numCellsZ;
    int resolution = TerrainConfig::gridResolution;

    CollisionShapeGrid() = default;

    CollisionShapeGrid(glm::vec2 gridMin, glm::vec2 gridMax, std::vector<entt::entity> objects);
    void insertObject(entt::entity object);
    std::vector<entt::entity> getObjectsInArea(const glm::vec2& gridMin, const glm::vec2& gridMax);
    std::vector<entt::entity> getGridObjects();
    std::vector<entt::entity> getAdjacentObjects(entt::entity objects);
    std::vector<entt::entity> getAdjacentObjects(const glm::vec3& worldPos);
};
