#include "BiomeMapGenerator.hpp"

float BiomeMapGenerator::generateBiomeNoise(int worldX, int worldZ) {
    float frequency = 0.0005f;
    float amplitude = 1.0f;
    float noiseValue = perlinNoise.perlin2D(worldX * frequency,  worldZ * frequency) * amplitude;

    return (noiseValue + 1) * 0.5f;
}

BiomeType BiomeMapGenerator::getBiomeAt(int worldX, int worldZ) {

    int x = worldX / biomeGridSize;
    int z = worldZ / biomeGridSize;

    x = std::clamp(x, 0, static_cast<int>(biomeMap.size() - 1));
    z = std::clamp(z, 0, static_cast<int>(biomeMap[0].size() - 1));

    return biomeMap[x][z];
}

void BiomeMapGenerator::generateBiomeMap() {

    int worldMinX = 0;
    int worldMaxX = 2048;
    int worldMinZ = 0;
    int worldMaxZ = 2048;

    biomeMap.resize(worldMaxX / biomeGridSize + 1, std::vector<BiomeType>(worldMaxZ / biomeGridSize + 1, BiomeType::DEFAULT));

    for (int z = worldMinZ / biomeGridSize; z < worldMaxZ / biomeGridSize; z++) {
        for (int x = worldMinX / biomeGridSize; x < worldMaxX / biomeGridSize; x++) {

            float biomeVal = generateBiomeNoise(x, z);

            BiomeType biome;
            if (biomeVal < 0.3f) {
                biome = BiomeType::PLAINS;
            }

            if (biomeVal < 0.6f) {
                biome = BiomeType::HILLS;
            }

            if (biomeVal < 1.0f) {
                biome = BiomeType::MOUNTAINS;
            }

            biomeMap[x][z] = biome;
        }
    }
}
