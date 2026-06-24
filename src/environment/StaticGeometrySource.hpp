#pragma once

#include "core/PrecompiledHeader.hpp"
#include <glm/gtc/random.hpp>
#include <queue>
#include <random>

#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Triangle.hpp"
#include "rendering/ModelUpdateable.hpp"
#include "TriangleGrid.hpp"
#include "TerrainConfig.hpp"

class Triangle;
class Model;

class StaticGeometrySource : public ModelUpdateable {
   public:
    TriangleGrid triangleGrid;

    StaticGeometrySource(Model* terrainModel, std::vector<Triangle*> triangles,
            int gridSize, int minX, int maxX, int minZ, int maxZ, uint32_t currentSeed,
            int triangleCount = TerrainConfig::triangleCount);
    ~StaticGeometrySource () = default;

    int gridSize, minX, maxX, minZ, maxZ;
    uint32_t currentSeed;

    void createModel() override {}

    std::vector<UniformData>& updateModelUniforms() override { return latestUniforms; }

    std::vector<Triangle*> getTriangles() { return triangles; }
    glm::mat4 getModelMatrix() { return model->modelMatrix; }
    Model* getModel() { return model; }
};