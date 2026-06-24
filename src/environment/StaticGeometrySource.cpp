#include "core/PrecompiledHeader.hpp"
#include "StaticGeometrySource.hpp"

#include "collision/ContactResolver.hpp"
#include "core/Core.hpp"
#include "environment/BiomeMapGenerator.hpp"
#include "environment/TriangleGrid.hpp"
#include "environment/Triangle.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/Mesh.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"

StaticGeometrySource::StaticGeometrySource(Model* terrainModel, std::vector<Triangle*> triangles,
                int gridSize, int minX, int maxX, int minZ, int maxZ,
                 uint32_t currentSeed, int triangleCount)
    : triangles(triangles),
      minX(minX),
      maxX(maxX),
      minZ(minZ),
      maxZ(maxZ),
      currentSeed(currentSeed) {
    this->shouldRender = true;
    this->model = terrainModel;
    this->triangleGrid = TriangleGrid(gridSize, glm::vec2(minX, minZ), glm::vec2(maxX, maxZ), this->triangles);
}