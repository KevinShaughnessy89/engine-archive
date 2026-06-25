#pragma once
#include "core/PrecompiledHeader.hpp"
#include "TerrainConfig.hpp"

class CollisionObject;

struct GridCell {
    glm::vec2 minCoord;
    glm::vec2 maxCoord;
    std::vector<CollisionObject*> objects;
};

class CollisionObjectGrid {
   public:
    std::vector<std::vector<GridCell>> grid;
    int gridSize;
    glm::vec2 worldMin, worldMax;
    int numCellsX, numCellsZ;
    glm::vec2 globalMax, globalMin;
    int width, depth;
    int resolution = TerrainConfig::gridResolution;

    CollisionObjectGrid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax,
                  std::vector<CollisionObject*>& objects);
    void insertObject(CollisionObject* object);
    std::vector<CollisionObject*> getObjectsInArea(const glm::vec2& worldMin,
                                                   const glm::vec2& worldMax);
    std::vector<CollisionObject*> getGridObjects();
    std::vector<CollisionObject*> getObjectsFromAdjacentGrids(const glm::vec3& worldPos);
};
