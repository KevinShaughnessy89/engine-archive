#pragma once
#include "core/PrecompiledHeader.hpp"
#include "TerrainConfig.hpp"

class Triangle;

struct GridCell {
    glm::vec2 minCoord;
    glm::vec2 maxCoord;
    std::vector<Triangle*> triangles;
};

class TriangleGrid {
   public:
    std::vector<std::vector<GridCell>> grid;
    int gridSize;
    glm::vec2 worldMin, worldMax;
    int numCellsX, numCellsZ;
    glm::vec2 globalMax, globalMin;
    int width, depth;
    int resolution = TerrainConfig::gridResolution;

    TriangleGrid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax,
                  std::vector<Triangle*>& triangles);
    void insertTriangle(Triangle* triangle);
    std::vector<Triangle*> getTrianglesInArea(const glm::vec2& worldMin,
                                               const glm::vec2& worldMax);
    std::vector<Triangle*> getGridTriangles();
    std::vector<Triangle*> getTrianglesFromAdjacentGrids(const glm::vec3& worldPos);
};
