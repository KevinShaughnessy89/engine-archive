#pragma once

#include "core/PrecompiledHeader.hpp"
#include "PerlinNoise.hpp"
#include "environment/BiomeMapGenerator.hpp"

class HeightMapGenerator {

    public:
         public:
            HeightMapGenerator();
            PerlinNoise perlinNoise;
            BiomeMapGenerator biomeMapGenerator;
            int HEIGHTMAP_RESOLUTION = 1024;
            int minX, maxX, minZ, maxZ, gridSize;
            int width, depth;
            float scale;
            float minHeight, maxHeight;
            void generate(int minX, int minZ, int maxX, int maxZ, int gridSize, uint32_t seed);
            BiomeType getBiomeTypeAt(int worldX, int worldZ);
            float clampHeightChange(float noiseValue, float previousHeight, BiomeType biome, const BiomeSettings& settings);
            std::vector<std::vector<float>> heightMap;
            std::vector<glm::vec3> normalMap;
            std::vector<std::vector<float>> getHeightMap() { return heightMap; }
            void generateHeightMap();
            void generateNormalMap();
            float generateOctaveNoise(float x, float z, int octaves, float baseFrequency, float persistence, float lacunarity);
            void laplacianSmooth(int iterations, float lambda);
            float heightMapAt(float x, float z);
            void generateNormalMapTexture();
            GLuint getNormalMapTexture() { return normalMapTexture; }

            GLuint normalMapTexture;
};