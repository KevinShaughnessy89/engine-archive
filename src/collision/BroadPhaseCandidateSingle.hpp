#pragma once
#include "core/PrecompiledHeader.hpp"

struct BroadphaseCandidateSingle {
    std::unique_ptr<CollisionObject> object;
};