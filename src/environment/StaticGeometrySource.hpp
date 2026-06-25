#pragma once

#include "core/PrecompiledHeader.hpp"
#include "CollisionShapeGrid.hpp"
#include "rendering/Model.hpp"

class Triangle;
class Model;

class StaticGeometrySource {
   public:
    CollisionShapeGrid triangleGrid;
    std::unique_ptr<Model> model;

    StaticGeometrySource(std::unique_ptr<Model> model, std::vector<CollisionShape*> shapes,
            int gridSize, int minX, int maxX, int minZ, int maxZ, uint32_t currentSeed,
            int triangleCount = TerrainConfig::triangleCount);
    ~StaticGeometrySource () = default;

    int gridSize, minX, maxX, minZ, maxZ;
    uint32_t currentSeed;
};