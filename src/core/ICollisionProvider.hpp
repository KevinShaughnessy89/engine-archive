#pragma once

#include "core/PrecompiledHeader.hpp"
#include "collision/BroadphaseCandidate.hpp"

class ICollisionProvider {
    public:
        virtual std::vector<std::shared_ptr<BroadphaseCandidate>> sweep() = 0;