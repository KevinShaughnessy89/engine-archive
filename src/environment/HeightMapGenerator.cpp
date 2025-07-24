#include "HeightMapGenerator.hpp"


HeightMapGenerator::HeightMapGenerator(uint32_t seed) {
    float maxHeight = -std::numeric_limits<float>::max();
    float minHeight = std::numeric_limits<float>::max();
    perlinNoise.setSeed(seed);
    biomeMapGenerator.generateBiomeMap();
}

void HeightMapGenerator::generate(int minX, int maxX, int minZ, int maxZ) {
    if (minX < worldMin.x) worldMin.x = minX;
    if (minZ < worldMin.y) worldMin.y = minZ;
    if (maxX > worldMax.x) worldMax.x = maxX;
    if (maxZ > worldMax.y) worldMax.y = maxZ;
    biomeMapGenerator.updateWorldMinMax(worldMin, worldMax);
    generateHeightMap(minX, maxX, minZ, maxZ);
    laplacianSmooth(25, 0.50f);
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


void HeightMapGenerator::generateHeightMap(int minX, int maxX, int minZ, int maxZ) {
    std::cout << "Generating height map...\n";

    int newGridSize = heightMap.size() + (maxX - minX) * (maxZ-minZ);

    heightMap.resize(newGridSize + 1, std::vector<float>(newGridSize + 1, 0.0f));

    for (int worldX = minX; worldX <= maxX; ++worldX) {
        for (int worldZ = minZ; worldZ <= maxZ; ++worldZ) {

            BiomeType biome = biomeMapGenerator.getBiomeTypeAt(worldX, worldZ);
            BiomeSettings settings = biomeMapGenerator.biomeSettings[biome];

            float noiseValue = generateOctaveNoise(
                worldX, worldZ, settings.octaves, settings.baseFrequency, settings.persistence, settings.lacunarity) * settings.heightScale;
            
            noiseValue = std::max(0.0f, noiseValue);

            // std::cout << "original noiseValue: " << noiseValue << std::endl;

            heightMap[worldX][worldZ] = noiseValue;

            if (heightMap[worldX][worldZ] > maxHeight) {
                maxHeight = heightMap[worldX][worldZ];
            }
            if (heightMap[worldX][worldZ] < minHeight) {
                minHeight = heightMap[worldX][worldZ];
            }

            // std::cout << "heightMap[" << worldX << "][" << worldZ << "]: " << noiseValue << std::endl;
        }
    }

    std::cout << "Height map generated with size: " << heightMap.size() << "x" << heightMap[0].size() << "\n";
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
    float amplitude = 100.0f;
    float maxValue = 0.0f; // Used for normalizing result to [-1, 1]

    for (int i = 0; i < octaves; i++) {
        float rawX = x;
        float rawZ = z;


        float scaledX = rawX * frequency;
        float scaledZ = rawZ * frequency;

        float rawNoise = perlinNoise.perlin2D(scaledX, scaledZ);

        // std::cout << "Raw noise at (" << scaledX << ", " << scaledZ << "): " << rawNoise << std::endl;

        float scaledNoise = rawNoise * amplitude;

        total += scaledNoise;

        maxValue += amplitude;

        amplitude *= persistence;

        frequency *= lacunarity;
    }

    float result = total / maxValue;
    return result;

}
float HeightMapGenerator::heightMapAt(float x, float z) { // input is world coordinates
    int heightMapX = static_cast<int>(x);
    int heightMapZ = static_cast<int>(z);

    heightMapX = std::clamp(heightMapX, 0, static_cast<int>(heightMap.size() - 1));
    heightMapZ = std::clamp(heightMapZ, 0, static_cast<int>(heightMap[0].size() - 1));

    float height = heightMap[heightMapX][heightMapZ];

    // std::cout << "Height at (" << x << ", " << z << ") is " << height << std::endl;

    return height;
}

BiomeType HeightMapGenerator::getBiomeTypeAt(int worldX, int worldZ) {
    return biomeMapGenerator.getBiomeTypeAt(worldX, worldZ);
}


void HeightMapGenerator::laplacianSmooth(int iterations, float lambda) {
    std::cout << "Running Laplacian smoothing on height map..." << std::endl;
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

    std::cout << "Smoothing completed." << std::endl;
}

// void HeightMapGenerator::applyBlurFilter() {
//     for (int x = minX; x < maxX - 1; x++) {
//         for (int z = minZ; z < maxZ - 1; z++) {
//             float sum = 0;
//             for (int dx = -1; dx <= 1; dx++) {
//                 for (int dz = -1; dz <= 1; dz++) {
//                     sum += heightMap[x + dx][z + dz];
//                 }
//             }
//             heightMap[x][z] = sum / 9.0f;
//         }
//     }
// }