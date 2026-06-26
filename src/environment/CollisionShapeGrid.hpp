#pragma once
#include "core/PrecompiledHeader.hpp"
#include "TerrainConfig.hpp"
#include "collision/CollisionAliases.hpp"

class CollisionObject;

struct GridCell {
    glm::vec2 minCoord;
    glm::vec2 maxCoord;
    std::vector<CollisionShape*> objects;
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
                  std::vector<CollisionShape*>& objects);
    void insertObject(CollisionShape* object);
    std::vector<CollisionShape*> getObjectsInArea(const glm::vec2& worldMin,
                                                   const glm::vec2& worldMax);
    std::vector<CollisionShape*> getGridObjects();
    std::vector<CollisionShape*> getAdjacentObjects(const glm::vec3& worldPos);

    std::vector<CollisionShape*> getAllObjects() { 
        std::vector<CollisionShape*> results;
        for (auto row : grid) {
            for (auto col : row) {
                auto temp = [row][col].objects;
                results.insert(results.end(), temp.begin(), temp.end());
            }
        }
    }
};
