#pragma once
#include "core/PrecompiledHeader.hpp"



struct PairHash_1 {
    std::size_t operator()(const glm::ivec2& p) const {
        // Combine the hash of the first and second elements
        auto hash1 = std::hash<int>{}(p.x);
        auto hash2 = std::hash<int>{}(p.y);
        return hash1 ^ (hash2 << 1);
    }
};
