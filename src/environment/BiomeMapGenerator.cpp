#include "BiomeMapGenerator.hpp"
#include "rendering/TextureManager.hpp"
#include <ctime>

float BiomeMapGenerator::generateBiomeNoise(int worldX, int worldZ) {
    float frequency = 0.2f;
    float amplitude = 1.0f;
    float raw = perlinNoise.perlin2D(worldX * frequency, worldZ * frequency);

    return (raw + 1) * 0.5f;
}

BiomeType BiomeMapGenerator::getBiomeTypeAt(int worldX, int worldZ) {

    worldX = std::clamp(worldX, 0, static_cast<int>(biomeMap.size() - 1));
    worldZ = std::clamp(worldZ, 0, static_cast<int>(biomeMap[0].size() - 1));

    BiomeType biome = biomeMap[worldX][worldZ];
    return biome;
}

void BiomeMapGenerator::generateBiomeMap(int minX, int minZ, int maxX, int maxZ) {

    this->minX = minX;
    this->maxX = maxX;
    this->minZ = minZ;
    this->maxZ = maxZ;

    BiomeNoiseStats stats;  // create the stats collector

    perlinNoise.setSeed(static_cast<uint32_t>(std::time(nullptr)));

    biomeMap.resize(maxX + 1, std::vector<BiomeType>(maxZ + 1, BiomeType::DEFAULT));
    biomeTextureData.reserve((maxZ - minZ + 1) * (maxX - minX + 1));
    
    for (int z = minZ; z <= maxZ; z++) {
        for (int x = minX; x <= maxX; x++) {

        float biomeVal = generateBiomeNoise(x, z);

        stats.record(biomeVal);  // record value for stats

        BiomeType biome;
        if (biomeVal < 0.45f) {
            // PLAINS: [0.0, 0.45)
            float local = biomeVal / 0.45f;
            if (local < 1.0f / 3.0f)
                biome = BiomeType::PLAINS_LOW;
            else if (local < 2.0f / 3.0f)
                biome = BiomeType::PLAINS_MED;
            else
                biome = BiomeType::PLAINS_HIGH;

        } else if (biomeVal < 0.60f) {
            // DESERT: [0.45, 0.60)
            float local = (biomeVal - 0.45f) / 0.15f;
            if (local < 1.0f / 3.0f)
                biome = BiomeType::DESERT_LOW;
            else if (local < 2.0f / 3.0f)
                biome = BiomeType::DESERT_MED;
            else
                biome = BiomeType::DESERT_HIGH;

        } else if (biomeVal < 0.80f) {
            // HILLS: [0.60, 0.80)
            float local = (biomeVal - 0.60f) / 0.20f;
            if (local < 1.0f / 3.0f)
                biome = BiomeType::HILLS_LOW;
            else if (local < 2.0f / 3.0f)
                biome = BiomeType::HILLS_MED;
            else
                biome = BiomeType::HILLS_HIGH;

        } else {
            // MOUNTAINS: [0.80, 1.0]
            float local = (biomeVal - 0.80f) / 0.20f;
            if (local < 1.0f / 3.0f)
                biome = BiomeType::MOUNTAINS_LOW;
            else if (local < 2.0f / 3.0f)
                biome = BiomeType::MOUNTAINS_MED;
            else
                biome = BiomeType::MOUNTAINS_HIGH;
        }

            biomeMap[x][z] = biome;
            biomeTextureData.push_back(static_cast<unsigned char>(biome));
        }
    }

    stats.printStats();  // print the collected stats
    createBiomeTexture();
}

void BiomeMapGenerator::createBiomeTexture() {
    glGenTextures(1, &biomeTexture);
    glBindTexture(GL_TEXTURE_2D, biomeTexture);

    int width = maxX - minX + 1;   // Number of X coordinates
    int height = maxZ - minZ + 1;  // Number of Z coordinates

    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, 
                GL_RED, GL_UNSIGNED_BYTE, biomeTextureData.data());

    // Set texture parameters (important for exact enum values)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}