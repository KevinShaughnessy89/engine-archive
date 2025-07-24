#pragma once

#include "core/PrecompiledHeader.hpp"
#include "PerlinNoise.hpp"
#include "environment/BiomeMapGenerator.hpp"

class HeightMapGenerator {

    public:
         public:
            HeightMapGenerator(uint32_t seed);
            PerlinNoise perlinNoise;
            BiomeMapGenerator biomeMapGenerator;
            int HEIGHTMAP_RESOLUTION = 1024;
            float scale;
            float minHeight, maxHeight;
            glm::vec2 worldMin = glm::vec2(0.0f), worldMax = glm::vec2(0.0f);
            void generate(int minX, int maxX, int minZ, int maxZ);
            BiomeType getBiomeTypeAt(int worldX, int worldZ);
            float clampHeightChange(float noiseValue, float previousHeight, BiomeType biome, const BiomeSettings& settings);
            std::vector<std::vector<float>> heightMap;
            std::vector<glm::vec3> normalMap;
            std::vector<std::vector<float>> getHeightMap() { return heightMap; }
            void generateHeightMap(int minX, int maxX, int minZ, int maxZ);
            float generateOctaveNoise(float x, float z, int octaves, float baseFrequency, float persistence, float lacunarity);
            void laplacianSmooth(int iterations, float lambda);
            void applyBlurFilter();
            float heightMapAt(float x, float z);
            GLuint getNormalMapTexture() { return normalMapTexture; }

            GLuint normalMapTexture;
};