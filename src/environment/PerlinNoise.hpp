#pragma once

#include <cstdint>   // for C++

class PerlinNoise {
    public:
        PerlinNoise() {}
        static uint32_t seed;
        static const int PERM_SIZE = 256;
        static uint8_t perm[2 * PERM_SIZE];
        static const int NUM_GRADIENTS = 12;
        float smoothstep(float t);
        static void initPermutationTable(uint32_t seed);
        void setSeed(uint32_t seed);
        float lerp(float a, float b, float t);
        float perlin2D(float x, float z);
        float octavePerlin2D(float x, float z, int octaves, float persistence, float lacunarity);
        float fade(float t);
        float grad(int hash, float x, float z) const;
};