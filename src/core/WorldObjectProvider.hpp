#pragma once

#include "core/PrecompiledHeader.hpp"
#include "collision/BroadphaseCandidatePair.hpp"
#include "collision/ICollisionProvider.hpp"
#include "collision/CollisionAliases"

class WorldObjectProvider {
    public:
        SweepReturnVector sweep();
        void addProvider(const std::unique_ptr<ICollisionProvider> provider);
        std::vector<std::unique_ptr<ICollisionProvider>> providers;
}