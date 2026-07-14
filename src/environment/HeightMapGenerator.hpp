#pragma once
#include "PerlinNoise.hpp"
#include "core/PrecompiledHeader.hpp"

class HeightMapGenerator {
   public:
   public:
    HeightMapGenerator(uint32_t seed);
    HeightMapGenerator() = default;
    PerlinNoise perlinNoise;
    int HEIGHTMAP_RESOLUTION = 1024;
    float scale;
    float minHeight, maxHeight;
    float generateOctaveNoise(float x, float z, int octaves, float baseFrequency, float persistence,
                              float lacunarity, float amplitude);
    void laplacianSmooth(std::vector<std::vector<float>>& heightMap, int iterations, float lambda);
    void applyBlurFilter();
    float bilerpHeightAt(const std::vector<std::vector<float>>& heightMap, float x, float z,
                         int minX, int minZ);
    float getHeightAt(float worldX, float worldZ);
    glm::vec3 getNormalAt(float worldX, float worldZ, float epsilon = 0.01f);
};
