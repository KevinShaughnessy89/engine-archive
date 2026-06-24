#pragma once

#include "core/PrecompiledHeader.hpp"
#include "collision/BroadphaseCandidatePair.hpp"

class ICollisionProvider {
    public:
        virtual std::vector<std::shared_ptr<BroadphaseCandidatePair>> query(const glm::vec3& position, float radius) = 0;
        virtual std::vector<std::shared_ptr<BroadphaseCandidatePair>> sweep() = 0;
};