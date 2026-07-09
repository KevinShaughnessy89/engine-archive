#pragma once

#include "rendering/InstancedMeshVertex.hpp"

enum class TreeType { Pine, Birch };

struct TreePlacementData {
    TreeType type;
    std::vector<InstancedMeshVertex> trees;
};