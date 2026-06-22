#pragma once
#include "core/PrecompiledHeader.hpp"
#include "TerrainConfig.hpp"

class TerrainTriangle;

struct GridCell {
    glm::vec2 minCoord;
    glm::vec2 maxCoord;
    std::vector<TerrainTriangle*> triangles;
};

class TerrainGrid {
   public:
    std::vector<std::vector<GridCell>> grid;
    int gridSize;
    glm::vec2 worldMin, worldMax;
    int numCellsX, numCellsZ;
    glm::vec2 globalMax, globalMin;
    int width, depth;
    int resolution = TerrainConfig::gridResolution;

    TerrainGrid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax,
                std::vector<TerrainTriangle*>& triangles);
    void insertTriangle(TerrainTriangle* triangle);
    std::vector<TerrainTriangle*> getTrianglesInArea(const glm::vec2& worldMin,
                                                     const glm::vec2& worldMax);
    std::vector<TerrainTriangle*> getGridTriangles();
    std::vector<TerrainTriangle*> getTrianglesFromAdjacentGrids(const glm::vec3& worldPos);
};
