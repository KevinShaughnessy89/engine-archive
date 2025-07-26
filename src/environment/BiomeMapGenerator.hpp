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
        std::unordered_map<BiomeType, BiomeSettings> biomeSettings = {

        // PLAINS - gentle, rolling terrain
        { BiomeType::PLAINS_LOW,  { 15.0f, 0.008f, 0.5f, 4, 2.0f } },
        { BiomeType::PLAINS_MED,  { 25.0f, 0.006f, 0.6f, 5, 2.0f } },
        { BiomeType::PLAINS_HIGH, { 40.0f, 0.005f, 0.65f, 6, 2.0f } },

        // MOUNTAINS - dramatic, detailed terrain
        { BiomeType::MOUNTAINS_LOW,  { 60.0f, 0.004f, 0.7f, 6, 2.2f } },
        { BiomeType::MOUNTAINS_MED,  { 100.0f, 0.003f, 0.75f, 7, 2.3f } },
        { BiomeType::MOUNTAINS_HIGH, { 150.0f, 0.002f, 0.8f, 8, 2.4f } },

        // HILLS - moderate rolling terrain
        { BiomeType::HILLS_LOW,  { 30.0f, 0.01f, 0.6f, 5, 2.0f } },
        { BiomeType::HILLS_MED,  { 50.0f, 0.008f, 0.65f, 6, 2.1f } },
        { BiomeType::HILLS_HIGH, { 75.0f, 0.006f, 0.7f, 7, 2.2f } },

        // DESERT - smooth with occasional dunes/features
        { BiomeType::DESERT_LOW,  { 12.0f, 0.01f, 0.4f, 3, 2.0f } },
        { BiomeType::DESERT_MED,  { 20.0f, 0.008f, 0.5f, 4, 2.1f } },
        { BiomeType::DESERT_HIGH, { 35.0f, 0.006f, 0.6f, 5, 2.2f } },

        // Fallback
        { BiomeType::DEFAULT, { 30.0f, 0.005f, 0.6f, 6, 2.0f } }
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
