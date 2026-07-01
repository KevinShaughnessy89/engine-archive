#include "StaticGeometrySource.hpp"

#include "core/PrecompiledHeader.hpp"

StaticGeometrySource::StaticGeometrySource(std::unique_ptr<Model> model,
                                           std::vector<entt::entity> shapes, int minX, int maxX,
                                           int minZ, int maxZ)
    : minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ) {
    this->model = std::move(model);
    this->collisionGrid = CollisionShapeGrid(glm::vec2(minX, minZ), glm::vec2(maxX, maxZ), shapes);
}