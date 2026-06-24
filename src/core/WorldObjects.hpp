#pragma once

#include "core/PrecompiledHeader.hpp"
#include "collision/BroadphaseCandidatePair.hpp"
#include "collision/ICollisionProvider.hpp"

class WorldObjects {
    public:
        std::vector<std::shared_ptr<BroadphaseCandidatePair>> query(const glm::vec3& position, float radius);
        std::vector<std::shared_ptr<BroadphaseCandidatePair>> sweep();
        void addProvider(const std::shared_ptr<ICollisionProvider> provider);
        std::vector<std::shared_ptr<ICollisionProvider>> providers;
}