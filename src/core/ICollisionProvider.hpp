#pragma once

#include "core/PrecompiledHeader.hpp"
#include "collision/BroadphaseCandidatePair.hpp"
#include "collision/CollisionObject.hpp"
#include "collision/CollisionAliases.hpp"

class ICollisionProvider {
    public:
        virtual SweepReturnVector sweep() = 0;
};