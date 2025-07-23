#include "BiomeMapGenerator.hpp"
#include "rendering/TextureManager.hpp"
#include <ctime>

float bias(float noise, float b) {
    return pow(noise, log(b) / log(0.5f));
}

float BiomeMapGenerator::generateBiomeNoise(int worldX, int worldZ) {
    float frequency = 0.0001f;
    float amplitude = 1.0f;
    float raw = perlinNoise.perlin2D(worldX * frequency, worldZ * frequency);
    float adjusted = (raw + 1) * 0.5f;

    return bias(raw, 0.3f); // Bias the noise to be more centered around 0.5

}

BiomeType BiomeMapGenerator::getBiomeTypeAt(int worldX, int worldZ) {

    worldX = std::clamp(worldX, 0, static_cast<int>(biomeMap.size() - 1));
    worldZ = std::clamp(worldZ, 0, static_cast<int>(biomeMap[0].size() - 1));

    BiomeType biome = biomeMap[worldX][worldZ];
    return biome;
}

void BiomeMapGenerator::generateBiomeMap(int minX, int minZ, int maxX, int maxZ) {
    std::cout << "Generating biome map from (" << minX << ", " << minZ << ") to (" << maxX << ", " << maxZ << ")...\n";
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

    std::cout << "Biome map completed." << std::endl;

    stats.printStats();  // print the collected stats

    printBiomeDistribution();
    createBiomeTexture();
}

void BiomeMapGenerator::createBiomeTexture() {
    std::cout << "Creating biome texture...\n";
    glGenTextures(1, &biomeTexture);
    glBindTexture(GL_TEXTURE_2D, biomeTexture);

    int width = maxX - minX ;   // Number of X coordinates
    int height = maxZ - minZ;  // Number of Z coordinates

    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8UI, width, height, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE, biomeTextureData.data());
    // Set texture parameters (important for exact enum values)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cout << "OpenGL Error: " << err << std::endl;
    }

    std::cout << "Biome texture created with ID: " << biomeTexture << "\n";
}

void BiomeMapGenerator::printBiomeDistribution() {
    std::map<BiomeType, int> biomeCount;
    
    // Initialize all biome types to 0
    for (int i = 0; i <= static_cast<int>(BiomeType::MOUNTAINS_HIGH); i++) {
        biomeCount[static_cast<BiomeType>(i)] = 0;
    }
    
    // Count biomes from texture data
    for (unsigned char biomeValue : biomeTextureData) {
        BiomeType biome = static_cast<BiomeType>(biomeValue);
        biomeCount[biome]++;
    }
    
    std::cout << "Biome Distribution:\n";
    const char* biomeNames[] = {
        "DEFAULT", "PLAINS_LOW", "PLAINS_MED", "PLAINS_HIGH",
        "DESERT_LOW", "DESERT_MED", "DESERT_HIGH",
        "HILLS_LOW", "HILLS_MED", "HILLS_HIGH",
        "MOUNTAINS_LOW", "MOUNTAINS_MED", "MOUNTAINS_HIGH"
    };
    
    for (const auto& pair : biomeCount) {
        if (pair.second > 0) {
            std::cout << biomeNames[static_cast<int>(pair.first)] << ": " << pair.second << "\n";
        }
    }
}