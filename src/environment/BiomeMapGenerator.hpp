#pragma once

#include "core/PrecompiledHeader.hpp"
#include "PerlinNoise.hpp"

enum class BiomeType {
    PLAINS,
    MOUNTAINS,
    HILLS,
    DESERT,
    DEFAULT
};

struct BiomeSettings {
    float heightScale;
    float baseFrequency;
    float persistence;
    int octaves;
    float lacunarity;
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
        BiomeType getBiomeAt(int worldX, int worldZ);

        PerlinNoise perlinNoise;
        int biomeGridSize = 128;

        std::vector<std::vector<BiomeType>> biomeMap;
        std::unordered_map<BiomeType, BiomeSettings> biomeSettings = {
            { BiomeType::PLAINS,    { 5.0f,   0.001f, 0.3f, 2 } },
            { BiomeType::HILLS,     { 20.0f,  0.003f, 0.5f, 4 } },
            { BiomeType::MOUNTAINS, { 100.0f, 0.007f, 0.6f, 6 } },
            { BiomeType::DEFAULT,  { 10.f, 0.001f, 0.5f, 5} }
        };

};