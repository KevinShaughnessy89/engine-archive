#pragma once
#include "PerlinNoise.hpp"
#include "core/PrecompiledHeader.hpp"

class HeightMapGenerator {
   public:
    HeightMapGenerator(uint32_t seed);
    HeightMapGenerator() = default;
    int HEIGHTMAP_RESOLUTION = 1024;
    float scale;
    float minHeight, maxHeight;
    float generateOctaveNoise(float x, float z, int octaves, float baseFrequency, float persistence,
                              float lacunarity, float amplitude, float (*noiseFn)(float, float));
    float generateOctaveNoiseSmooth(float x, float z, float octaves, float baseFrequency,
                                    float persistence, float lacunarity, float amplitude,
                                    float (*noiseFn)(float, float));
    void laplacianSmooth(std::vector<std::vector<float>>& heightMap, int iterations, float lambda);
    void applyBlurFilter();
    float getRidgeNoise(float noise);
    float bilerpHeightAt(const std::vector<std::vector<float>>& heightMap, float x, float z,
                         int minX, int minZ);
    float getHeightAt(float worldX, float worldZ);
    float getHeightAtLegacy(float worldX, float worldZ);
    glm::vec3 getNormalAt(float worldX, float worldZ, float epsilon = 0.01f);
};
