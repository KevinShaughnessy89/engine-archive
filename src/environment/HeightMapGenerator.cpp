#include "HeightMapGenerator.hpp"


HeightMapGenerator::HeightMapGenerator() {
    float maxHeight = -std::numeric_limits<float>::max();
    float minHeight = std::numeric_limits<float>::max();
}

void HeightMapGenerator::generate(int minX, int minZ, int maxX, int maxZ, int gridSize, uint32_t seed) {
    this->maxX = maxX;
    this->minX = minX;
    this->maxZ = maxZ;
    this->gridSize = gridSize;
    this->minZ = minZ;
    this->scale = 1;
    width = maxX - minX;
    depth = maxZ - minZ;
    perlinNoise.setSeed(seed);
    biomeMapGenerator.generateBiomeMap(minX, minZ, maxX, maxZ);;
    generateHeightMap();
    laplacianSmooth(25, 0.50f);
    generateNormalMap();
}

float HeightMapGenerator::clampHeightChange(float noiseValue, float previousHeight, BiomeType biome, const BiomeSettings& settings) {
    float maxSlope = 10.0f; // default fallback

    switch (biome) {
        case BiomeType::MOUNTAINS_LOW:
            maxSlope = settings.maxMountainSlope * 0.5f;
            break;
        case BiomeType::MOUNTAINS_MED:
            maxSlope = settings.maxMountainSlope * 0.75f;
            break;
        case BiomeType::MOUNTAINS_HIGH:
            maxSlope = settings.maxMountainSlope;
            break;

        case BiomeType::HILLS_LOW:
            maxSlope = settings.maxHillSlope * 0.5f;
            break;
        case BiomeType::HILLS_MED:
            maxSlope = settings.maxHillSlope * 0.75f;
            break;
        case BiomeType::HILLS_HIGH:
            maxSlope = settings.maxHillSlope;
            break;

        case BiomeType::PLAINS_LOW:
        case BiomeType::PLAINS_MED:
        case BiomeType::PLAINS_HIGH:
            maxSlope = settings.maxPlainsSlope;
            break;

        case BiomeType::DESERT_LOW:
        case BiomeType::DESERT_MED:
        case BiomeType::DESERT_HIGH:
            maxSlope = settings.maxDesertSlope;
            break;

        default:
            break;
    }

    float delta = noiseValue - previousHeight;
    return previousHeight + std::clamp(delta, -maxSlope, maxSlope);
}


/**
 * Terrain Generation Parameters:
 * 
 * int octaves:
 *     - The number of layers of noise added together.
 *     - More octaves create more detail by stacking higher-frequency noise on top of lower-frequency noise.
 *     - Too many octaves can slow down generation and make terrain look overly noisy.
 * 
 * float persistence:
 *     - Controls how much each subsequent octave contributes to the final height.
 *     - A lower value (e.g., 0.3) makes higher octaves fade out faster, resulting in smoother terrain.
 *     - A higher value (e.g., 0.7) keeps the detail from later octaves more pronounced, creating rougher terrain.
 * 
 * float lacunarity:
 *     - Determines how much the frequency increases between octaves.
 *     - A value > 1 increases frequency each octave, adding finer detail at each level.
 *     - For example, lacunarity = 2.0 doubles the frequency at each step.
 * 
 * float baseFrequency:
 *     - The starting frequency of the noise.
 *     - Lower base frequencies result in larger, smoother terrain features.
 *     - Higher base frequencies lead to more compact and rapidly changing features.
 *
 * Together, these parameters shape the terrain's *scale*, *roughness*, and *detail level*.
 */


void HeightMapGenerator::generateHeightMap() {

    heightMap.resize(width + 1, std::vector<float>(depth + 1, 0.0f));

    for (int localZ = 0; localZ <= depth; ++localZ) {
        for (int localX = 0; localX <= width; ++localX) {
            float worldX = (minX + localX);
            float worldZ = (minZ + localZ);


            BiomeType biome = biomeMapGenerator.getBiomeTypeAt(worldX, worldZ);
            BiomeSettings settings = biomeMapGenerator.biomeSettings[biome];

            float noiseValue = generateOctaveNoise(
                worldX, worldZ, settings.octaves, settings.baseFrequency, settings.persistence, settings.lacunarity) * settings.heightScale;
            
            noiseValue = std::max(0.0f, noiseValue);

            if (localX != 0 && localZ != 0)
            {
                float previousHeight = heightMap[localX - 1][localZ - 1];
                noiseValue = clampHeightChange(noiseValue, previousHeight, biome, settings);
            }

            heightMap[localX][localZ] = noiseValue;

            if (heightMap[localX][localZ] > maxHeight) {
                maxHeight = heightMap[localX][localZ];
            }
            if (heightMap[localX][localZ] < minHeight) {
                minHeight = heightMap[localX][localZ];
            }

            // std::cout << "heightMap[" << worldX << "][" << worldZ << "]: " << noiseValue << std::endl;
        }
    }
}

/*
 * float frequency = baseFrequency;
 *   - Sets the initial noise frequency (scale) for the first octave.
 *   - Lower values produce broader, smoother terrain features.
 *
 * float amplitude = 1.0f;
 *   - Sets the starting amplitude (height contribution) for the first octave.
 *   - Controls how much influence this octave’s noise has on the final terrain.
 */

float HeightMapGenerator::generateOctaveNoise(float x, float z, int octaves, float baseFrequency, float persistence, float lacunarity) {
    float total = 0.0f;
    float frequency = baseFrequency;
    float amplitude = 1.0f;
    float maxValue = 0.0f; // Used for normalizing result to [-1, 1]
    
    for (int i = 0; i < octaves; i++) {
        total += perlinNoise.perlin2D(x * frequency, z * frequency) * amplitude;
        
        maxValue += amplitude;
        
        amplitude *= persistence;  // Decrease amplitude for next octave
        frequency *= lacunarity;   // Increase frequency for next octave
    }
    
    return total / maxValue; // Normalize to [-1, 1] range
}
float HeightMapGenerator::heightMapAt(float x, float z) { // input is world coordinates
    int heightMapX = static_cast<int>(x - minX);
    int heightMapZ = static_cast<int>(z - minZ);

    heightMapX = std::clamp(heightMapX, 0, static_cast<int>(heightMap.size() - 1));
    heightMapZ = std::clamp(heightMapZ, 0, static_cast<int>(heightMap[0].size() - 1));

    return heightMap[heightMapX][heightMapZ];
}

BiomeType HeightMapGenerator::getBiomeTypeAt(int worldX, int worldZ) {
    return biomeMapGenerator.getBiomeTypeAt(worldX, worldZ);
}

void HeightMapGenerator::generateNormalMap() {

    float width = (maxX - minX) + 1;
    float height = (maxZ - minZ + 1);
    normalMap.resize( width * height );

    for (int x = 1; x <= (maxX - minX); x++) {
        for (int z = 1; z <= (maxZ - minZ); z++) {
            float left = heightMapAt(x - 1, z);
            float right = heightMapAt(x + 1, z);
            float down = heightMapAt(x, z - 1);
            float up = heightMapAt(x, z + 1);

            glm::vec3 normal = glm::normalize(glm::vec3(left - right, 2.0f, down - up));

            normal = normal * 0.50f + glm::vec3(0.5);

            normalMap[x + z * width] = normal;
        }
    }

    generateNormalMapTexture();
}


void HeightMapGenerator::laplacianSmooth(int iterations, float lambda) {
    int rows = heightMap.size();
    int cols = heightMap[0].size();
    std::vector<std::vector<float>> smoothed = heightMap;

    for (int iter = 0; iter < iterations; iter++) {
        for (int i = 1; i < rows - 1; i++) {
            for (int j = 1; j < cols - 1; j++) {
                double neighborAverage = (smoothed[i-1][j] + smoothed[i+1][j] + smoothed[i][j-1] + smoothed[i][j+1]) / 4.0;
                heightMap[i][j] += lambda * (neighborAverage - smoothed[i][j]);
            } 
        }
        smoothed = heightMap;
    }
}

void HeightMapGenerator::generateNormalMapTexture() {

    glGenTextures(1, &normalMapTexture);
    glBindTexture(GL_TEXTURE_2D, normalMapTexture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, (maxX - minX), (maxZ - minZ), 0, GL_RGB, GL_UNSIGNED_BYTE, normalMap.data());

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glGenerateMipmap(GL_TEXTURE_2D);
}