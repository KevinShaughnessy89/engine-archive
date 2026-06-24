#pragma once

#include "core/PrecompiledHeader.hpp"

class WorldObjects {

    public:
        std::vector<std::shared_ptr<CollisionObject>> query(const glm::vec3& start, const glm::vec3& end);
        void addProvider(const std::shared_ptr<ICollisionProvider> provider);
        std::vector<std::shared_ptr<ICollisionProvider>> providers;
}