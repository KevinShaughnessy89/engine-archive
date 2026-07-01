#pragma once

#include "CollisionShapeGrid.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"
#include "rendering/Model.hpp"

class StaticGeometrySource {
   public:
    CollisionShapeGrid collisionGrid;
    std::unique_ptr<Model> model;

    StaticGeometrySource(std::unique_ptr<Model> model, std::vector<entt::entity> shapes, int minX,
                         int maxX, int minZ, int maxZ);
    ~StaticGeometrySource() = default;

    Model* getModel() { return model.get(); }

    int minX, maxX, minZ, maxZ;
    uint32_t currentSeed;
};