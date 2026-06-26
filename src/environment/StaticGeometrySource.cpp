#include "core/PrecompiledHeader.hpp"
#include "StaticGeometrySource.hpp"

#include "collision/ContactResolver.hpp"
#include "core/Core.hpp"
#include "environment/BiomeMapGenerator.hpp"
#include "environment/CollisionShapeGrid.hpp"
#include "collision/shapes/Triangle.hpp"
#include "rendering/Model.hpp"

StaticGeometrySource::StaticGeometrySource(std::unique_ptr<Model> model, std::vector<CollisionShape*> shapes,
                int gridSize, int minX, int maxX, int minZ, int maxZ,
                 uint32_t currentSeed, int triangleCount)
    : 
      minX(minX),
      maxX(maxX),
      minZ(minZ),
      maxZ(maxZ),
      currentSeed(currentSeed) {
    this->model = std::move(model);
    this->collisionGrid = CollisionShapeGrid(gridSize, glm::vec2(minX, minZ), glm::vec2(maxX, maxZ), shapes);
}