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

void BiomeMapGenerator::updateWorldMinMax(glm::vec2 worldMin, glm::vec2 worldMax) {
    this->worldMin = worldMin;
    this->worldMax = worldMax;
}

BiomeType BiomeMapGenerator::getBiomeTypeAt(int worldX, int worldZ) {
    
    float biomeMapSize = 5096.0f;

    if (worldX < 0) worldX = -worldX;
    if (worldZ < 0) worldZ = -worldZ;

    float wrappedX = fmod(worldX, biomeMapSize) / biomeMapSize;
    float wrappedZ = fmod(worldZ, biomeMapSize) / biomeMapSize;

    int gridX = static_cast<int>(biomeMapSize * wrappedX);
    int gridZ = static_cast<int>(biomeMapSize * wrappedZ);

    // invert the grid position when in negative coordinate space to maintain a sense of randomness
    gridX = worldX < 0 ? biomeMap.size() - gridX : gridX;
    gridZ = worldZ < 0 ? biomeMap.size() - gridZ : gridZ;

    gridX = std::clamp(gridX, 0, static_cast<int>(biomeMap.size() - 1));
    gridZ = std::clamp(gridZ, 0, static_cast<int>(biomeMap[0].size() - 1));

    BiomeType biome = biomeMap[gridX][gridZ];

    return biome;
}

void BiomeMapGenerator::generateBiomeMap() {

    BiomeNoiseStats stats;  // create the stats collector

    perlinNoise.setSeed(static_cast<uint32_t>(std::time(nullptr)));

    biomeMap.resize(gridResolution + 1, std::vector<BiomeType>(gridResolution + 1, BiomeType::DEFAULT));
    biomeTextureData.reserve(pow(gridResolution + 1, 2));
    
    for (int z = 0; z <= gridResolution; z++) {
        for (int x = 0; x <= gridResolution; x++) {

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

    std::cout << "biomeTextureData.size() = " << biomeTextureData.size() << std::endl;

    int width = gridResolution + 1;
    int height = gridResolution + 1;

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // Prevent buffer overflow on non-4-aligned rowsreset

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