#pragma once
#include "PerlinNoise.hpp"
#include "core/PrecompiledHeader.hpp"

// Stateless free functions (the seed lives in PerlinNoise), so no instances are needed.
namespace HeightMapGenerator {
float generateOctaveNoise(float x, float z, int octaves, float baseFrequency, float persistence,
                          float lacunarity, float amplitude, float (*noiseFn)(float, float));
float generateOctaveNoiseSmooth(float x, float z, float octaves, float baseFrequency,
                                float persistence, float lacunarity, float amplitude,
                                float (*noiseFn)(float, float));
float generateErosionFbm(float x, float z, float octaves, float baseFrequency, float persistence,
                         float lacunarity, float amplitude, float (*noiseFn)(float, float));
void laplacianSmooth(std::vector<std::vector<float>>& heightMap, int iterations, float lambda);
void thermalErode(std::vector<std::vector<float>>& heightMap, int iterations);
// Samples a chunk's baked heightmap: (triangleCount+3)^2 grid with a 1-sample border at index 0.
float bilerpHeightAt(const std::vector<std::vector<float>>& heightMap, float x, float z, int minX,
                     int minZ);
float getHeightAt(float worldX, float worldZ);
glm::vec3 getNormalAt(float worldX, float worldZ, float epsilon = 0.01f);
}  // namespace HeightMapGenerator
