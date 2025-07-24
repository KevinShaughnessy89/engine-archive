#pragma once

#include "core/PrecompiledHeader.hpp"
#include "PerlinNoise.hpp"
#include "core/Core.hpp"

enum class BiomeType : int {
    PLAINS_LOW    = 0,
    PLAINS_MED    = 1,
    PLAINS_HIGH   = 2,

    MOUNTAINS_LOW = 3,
    MOUNTAINS_MED = 4,
    MOUNTAINS_HIGH= 5,

    HILLS_LOW     = 6,
    HILLS_MED     = 7,
    HILLS_HIGH    = 8,

    DESERT_LOW    = 9,
    DESERT_MED    = 10,
    DESERT_HIGH   = 11,

    DEFAULT       = 12
};


struct BiomeSettings {
    float heightScale;
    float baseFrequency;
    float persistence;
    int octaves;
    float lacunarity;
    float maxMountainSlope = 15.0f;
    float maxHillSlope = 10.0f;
    float maxPlainsSlope = 5.0f;
    float maxDesertSlope = 5.0f;
};

namespace std {
    template <>
    struct hash<BiomeType> {
        std::size_t operator()(const BiomeType& biome) const noexcept {
            return static_cast<std::size_t>(biome);
        }
    };
}

class BiomeMapGenerator {

    public:
        BiomeMapGenerator() {};
        void generateBiomeMap();
        float generateBiomeNoise(int worldX, int worldZ);
        BiomeType getBiomeTypeAt(int worldX, int worldZ);
        void updateWorldMinMax(glm::vec2 worldMin, glm::vec2 worldMax);
        std::vector<unsigned char> biomeTextureData;
        void createBiomeTexture();
        void printBiomeDistribution();
        GLuint getBiomeTexture() const { return biomeTexture; }
        GLuint biomeTexture;
        int gridResolution = 64;
        glm::vec2 worldMin = glm::vec2(0.0f), worldMax = glm::vec2(0.0f);

        PerlinNoise perlinNoise;

        std::vector<std::vector<BiomeType>> biomeMap;
        // heightScale, baseFrequency, persistence, octaves, lacunarity
        std::unordered_map<BiomeType, BiomeSettings> biomeSettings = {
            // PLAINS
            { BiomeType::PLAINS_LOW,  { 200.0f, 0.0005f, 0.2f, 1, 1.0f } },
            { BiomeType::PLAINS_MED,  { 400.0f, 0.0010f, 0.3f, 2, 1.0f } },
            { BiomeType::PLAINS_HIGH, { 700.0f, 0.0012f, 0.4f, 2, 1.0f } },

            // MOUNTAINS
            { BiomeType::MOUNTAINS_LOW,  { 500.0f, 0.0008f, 0.5f, 3, 1.0f } },
            { BiomeType::MOUNTAINS_MED,  { 800.0f, 0.0010f, 0.6f, 3, 1.2f } },
            { BiomeType::MOUNTAINS_HIGH, { 1200.0f, 0.0015f, 0.7f, 4, 1.4f } },

            // HILLS
            { BiomeType::HILLS_LOW,  { 200.0f, 0.0010f, 0.3f, 2, 1.0f } },
            { BiomeType::HILLS_MED,  { 500.0f, 0.0020f, 0.4f, 3, 1.0f } },
            { BiomeType::HILLS_HIGH, { 700.0f, 0.0030f, 0.5f, 4, 1.0f } },

            // DESERT
            { BiomeType::DESERT_LOW,  { 200.0f,  0.0008f, 0.2f, 1, 1.0f } },
            { BiomeType::DESERT_MED,  { 300.0f, 0.0010f, 0.3f, 2, 1.0f } },
            { BiomeType::DESERT_HIGH, { 600.0f, 0.0015f, 0.4f, 2, 1.0f } },

            // Fallback
            { BiomeType::DEFAULT, { 200.0f, 0.0010f, 0.5f, 5, 1.0f } }
        };
    };


class BiomeNoiseStats {
    float minVal = std::numeric_limits<float>::max();
    float maxVal = std::numeric_limits<float>::lowest();
    int frequency[10] = {0};

public:
    void record(float val) {
        if (val < minVal) minVal = val;
        if (val > maxVal) maxVal = val;

        int bin = static_cast<int>(val * 10);
        if (bin < 0) bin = 0;
        if (bin > 9) bin = 9;
        frequency[bin]++;
    }

    void printStats() const {
        std::cout << "Biome noise value range: [" << minVal << ", " << maxVal << "]\n";
        std::cout << "Frequency distribution (intervals of 0.1):\n";
        for (int i = 0; i < 10; i++) {
            float intervalStart = i * 0.1f;
            float intervalEnd = intervalStart + 0.1f;
            std::cout << "[" << intervalStart << ", " << intervalEnd << "): " << frequency[i] << "\n";
        }
    }
};
