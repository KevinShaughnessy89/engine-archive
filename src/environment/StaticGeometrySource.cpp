#include "StaticGeometrySource.hpp"

#include "core/PrecompiledHeader.hpp"

StaticGeometrySource::StaticGeometrySource(std::unique_ptr<Model> model,
                                           std::vector<entt::entity> shapes, int gridSize, int minX,
                                           int maxX, int minZ, int maxZ, uint32_t currentSeed,
                                           int triangleCount)
    : minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ), currentSeed(currentSeed) {
    this->model = std::move(model);
    this->collisionGrid =
        CollisionShapeGrid(gridSize, glm::vec2(minX, minZ), glm::vec2(maxX, maxZ), shapes);
}