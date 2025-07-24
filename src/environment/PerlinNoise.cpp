#include "PerlinNoise.hpp"
#include "core/PrecompiledHeader.hpp"

uint8_t PerlinNoise::perm[PerlinNoise::PERM_SIZE * 2];
uint32_t PerlinNoise::seed = 0;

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

// optimized approach to producing gradients. Uses bitwise operations to create
// psuedo random gradients without direction vectors.
float PerlinNoise::grad(int hash, float x, float z) const {
    int h = hash & 15;
    float u = (h < 8) ? x : z;
    float v = (h < 4) ? z : ((h == 12 || h == 14) ? x : 0);
    return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
}

void PerlinNoise::setSeed(uint32_t newSeed) {
    seed = newSeed;
    initPermutationTable(seed);
}

float PerlinNoise::perlin2D(float x, float z) {
    int X = static_cast<int>(std::floor(x)) & 255;
    int Z = static_cast<int>(std::floor(z)) & 255;

    x -= std::floor(x);
    z -= std::floor(z);

    float u = fade(x);
    float w = fade(z);

    int A  = perm[X] + Z;
    int AA = perm[A];
    int AB = perm[A + 1];
    int B  = perm[X + 1] + Z;
    int BA = perm[B];
    int BB = perm[B + 1];


    float result = lerp(w, lerp(u, grad(perm[AA]    , x, z),
                            grad(perm[BA], x-1, z)),
                    lerp(u, grad(perm[AB], x, z-1),
                            grad(perm[BB], x-1, z-1)));

    result = std::max(-1.0f, std::min(1.0f, result));  // clamp strictly to [-1,1]

    // std::cout << "noise for x: " << x << ", z: " << z << " is " << result << std::endl;
    
    return result;
}

float cubicInterpolate(float p0, float p1, float p2, float p3, float t) {
    float a0 = p3 - p2 - p0 + p1;
    float a1 = p0 - p1 - a0;
    float a2 = p2 - p0;
    float a3 = p1;
    return a0 * t * t * t + a1 * t * t + a2 * t + a3;
}