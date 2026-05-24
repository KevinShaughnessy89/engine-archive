#pragma once
#include "core/PrecompiledHeader.hpp"

#include <cstdint>   // for C++

class PerlinNoise {
    public:
        PerlinNoise() {}
        uint32_t seed = 0;
        static constexpr int PERM_SIZE = 256;
        uint8_t perm[2 * PERM_SIZE];
        const int NUM_GRADIENTS = 12;
        float smoothstep(float t);
        void initPermutationTable(uint32_t seed);
        void setSeed(uint32_t seed);
        float lerp(float a, float b, float t);
        float perlin2D(float x, float z);
        float fade(float t);
        float grad(int hash, float x, float z) const;
};
