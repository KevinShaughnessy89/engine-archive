#include "core/PrecompiledHeader.hpp"
#include "PerlinNoise.hpp"


#define ENABLE_LOGGING
#include <common/log.hpp>

void PerlinNoise::initPermutationTable(uint32_t seed) {
    std::vector<uint8_t> p(PERM_SIZE);
    for (int i = 0; i < PERM_SIZE; ++i) {
        p[i] = i;
    }

    std::mt19937 gen(seed);
    std::shuffle(p.begin(), p.end(), gen);

    // Copy to perm table twice for overflow
    for (int i = 0; i < PERM_SIZE; ++i) {
        perm[i] = p[i];
        perm[i + PERM_SIZE] = p[i];
    }
}

float PerlinNoise::smoothstep(float t) {
    return t * t * (3 - 2 * t);
} 

float PerlinNoise::lerp(float a, float b, float t) {
    float result = a + t * (b - a);
    return result;
}

float PerlinNoise::fade(float t) {
    return t * t * t * (t * (t * 6 - 15) + 10);
}

float PerlinNoise::grad(int hash, float x, float z) const {
    int h = hash & 3;  // Keep only last 2 bits for 4 directions
    switch(h) {
        case 0: return  x + z;
        case 1: return -x + z;
        case 2: return  x - z;
        case 3: return -x - z;
    }
    return 0;
}

void PerlinNoise::setSeed(uint32_t newSeed) {
    seed = newSeed;
    LOG("SEED SET: " << seed << std::endl);
    initPermutationTable(seed);
}

float PerlinNoise::perlin2D(float x, float z) {
    int origX = static_cast<int>(x);
    int origZ = static_cast<int>(z);

    int X = static_cast<int>(std::floor(x)) & 255;
    int Z = static_cast<int>(std::floor(z)) & 255;

    float xf = x - std::floor(x);
    float zf = z - std::floor(z);

    float u = fade(xf);
    float w = fade(zf);

    int A  = perm[X] + Z;
    int AA = perm[A];
    int AB = perm[A + 1];
    int B  = perm[X + 1] + Z;
    int BA = perm[B];
    int BB = perm[B + 1];

    float gAA = grad(perm[AA], xf, zf);
    float gBA = grad(perm[BA], xf - 1, zf);
    float gAB = grad(perm[AB], xf, zf - 1);
    float gBB = grad(perm[BB], xf - 1, zf - 1);

    float lerpX1 = lerp(gAA, gBA, u);
    float lerpX2 = lerp(gAB, gBB, u);
    float result = lerp(lerpX1, lerpX2, w);
    result = std::max(-1.0f, std::min(1.0f, result));

    // // Logging
    // LOG("=== Perlin2D Debug ===");
    // LOG("Input coords: (" << x << ", " << z << ")");
    // LOG("Floor coords: (" << X << ", " << Z << ")");
    // LOG("Fractional: (" << xf << ", " << zf << ")");
    // LOG("Fade: u = " << u << ", w = " << w);
    // LOG("Perm indices: A = " << A << ", B = " << B);
    // LOG("AA = " << AA << ", AB = " << AB << ", BA = " << BA << ", BB = " << BB);
    // LOG("Gradients:");
    // LOG("  grad(AA): " << gAA << ", grad(BA): " << gBA);
    // LOG("  grad(AB): " << gAB << ", grad(BB): " << gBB);
    // LOG("LerpX1 = " << lerpX1 << ", LerpX2 = " << lerpX2);
    // LOG("Final noise = " << result);
    // LOG("======================");

    return result;
}


float cubicInterpolate(float p0, float p1, float p2, float p3, float t) {
    float a0 = p3 - p2 - p0 + p1;
    float a1 = p0 - p1 - a0;
    float a2 = p2 - p0;
    float a3 = p1;
    return a0 * t * t * t + a1 * t * t + a2 * t + a3;
}
