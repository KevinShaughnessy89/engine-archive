#include "HeightMapGenerator.hpp"

#include "Biomes.hpp"
#include "EnvironmentState.hpp"

HeightMapGenerator::HeightMapGenerator(uint32_t seed) {
    float maxHeight = -std::numeric_limits<float>::max();
    float minHeight = std::numeric_limits<float>::max();
    perlinNoise.setSeed(seed);
}

/**
 * Terrain Generation Parameters:
 *
 * int octaves:
 *     - The number of layers of noise added together.
 *     - More octaves create more detail by stacking higher-frequency noise on top of
 * lower-frequency noise.
 *     - Too many octaves can slow down generation and make terrain look overly noisy.
 *
 * float persistence:
 *     - Controls how much each subsequent octave contributes to the final height.
 *     - A lower value (e.g., 0.3) makes higher octaves fade out faster, resulting in smoother
 * terrain.
 *     - A higher value (e.g., 0.7) keeps the detail from later octaves more pronounced, creating
 * rougher terrain.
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

/*
 * float frequency = baseFrequency;
 *   - Sets the initial noise frequency (scale) for the first octave.
 *   - Lower values produce broader, smoother terrain features.
 *
 * float amplitude = 1.0f;
 *   - Sets the starting amplitude (height contribution) for the first octave.
 *   - Controls how much influence this octaveâ€™s noise has on the final terrain.
 */

float HeightMapGenerator::getHeightAt(float worldX, float worldZ) {
    float x1 = generateOctaveNoise(worldX, worldZ, 1, 0.002f, 1.0f, 1.0f, 1.0f);
    float x2 = generateOctaveNoise(worldX, worldZ, 1, 0.001f, 1.0f, 1.0f, 1.0f);

    std::vector<float> weights(biomes.size());
    float totalWeight = 0.0f;
    for (int i = 0; i < biomes.size(); i++) {
        float distance =
            glm::distance(glm::vec2(x1, x2), glm::vec2(biomes[i].targetX, biomes[i].targetZ));
        weights[i] = 1.0 / (1.0 + distance);  // Inverse distance weighting
        totalWeight += weights[i];
    }

    for (auto& weight : weights) weight /= totalWeight;  // normalize

    float finalMacroAmplitude = 0.0f;
    float finalMacroFrequency = 0.0f;
    float finalDetailAmplitude = 0.0f;
    float finalMicroFrequency = 0.0f;
    float finalLacunarity = 0.0f;
    float finalPersistence = 0.0f;
    float finalOctaves = 0.0f;
    for (int i = 0; i < biomes.size(); i++) {
        finalMacroAmplitude += weights[i] * biomes[i].macroAmplitude;
        finalMacroFrequency += weights[i] * biomes[i].macroFrequency;
        finalDetailAmplitude += weights[i] * biomes[i].detailAmplitude;
        finalMicroFrequency += weights[i] * biomes[i].microFrequency;
        finalLacunarity += weights[i] * biomes[i].lacunarity;
        finalPersistence += weights[i] * biomes[i].persistence;
        finalOctaves += weights[i] * biomes[i].octaves;
    }

    float macroShape =
        generateOctaveNoise(worldX, worldZ, 1, finalMacroFrequency, 1.0f, 1.0f, 1.0f);
    float microDetail = generateOctaveNoise(worldX, worldZ, int(finalOctaves), finalMicroFrequency,
                                            finalPersistence, finalLacunarity, 1.0f);

    float h = macroShape * finalMacroAmplitude + microDetail * finalDetailAmplitude;

    // std::cout << "worldX=" << worldX << " worldZ=" << worldZ << " finalFreq=" << finalFrequency
    //           << " finalOctaves=" << finalOctaves << " rawNoiseResult=" << h
    //           << " finalAmplitude=" << finalAmplitude << "\n";

    return h;
}

float HeightMapGenerator::generateOctaveNoise(float x, float z, int octaves, float baseFrequency,
                                              float persistence, float lacunarity,
                                              float amplitude) {
    float total = 0.0f;
    float frequency = baseFrequency;
    float maxValue = 0.0f;  // Used for normalizing result to [-1, 1]

    for (int i = 0; i < octaves; i++) {
        float rawX = x;
        float rawZ = z;

        float scaledX = rawX * frequency;
        float scaledZ = rawZ * frequency;

        float rawNoise = perlinNoise.perlin2D(scaledX, scaledZ);

        float scaledNoise = rawNoise * amplitude;

        total += scaledNoise;

        maxValue += amplitude;

        amplitude *= persistence;

        frequency *= lacunarity;
    }

    float result = total / maxValue;
    return result;
}

float HeightMapGenerator::bilerpHeightAt(const std::vector<std::vector<float>>& heightMap, float x,
                                         float z, int minX, int minZ) {
    // Convert world coordinates to heightmap space
    float heightMapX = x - minX;
    float heightMapZ = z - minZ;

    // Get the integer coordinates of the bottom-left texel
    int x0 = static_cast<int>(std::floor(heightMapX));
    int z0 = static_cast<int>(std::floor(heightMapZ));
    int x1 = x0 + 1;
    int z1 = z0 + 1;

    // Clamp coordinates to valid heightmap bounds
    x0 = std::clamp(x0, 0, static_cast<int>(heightMap.size() - 1));
    x1 = std::clamp(x1, 0, static_cast<int>(heightMap.size() - 1));
    z0 = std::clamp(z0, 0, static_cast<int>(heightMap[0].size() - 1));
    z1 = std::clamp(z1, 0, static_cast<int>(heightMap[0].size() - 1));

    // Calculate fractional offsets (0.0 to 1.0)
    float fx = heightMapX - std::floor(heightMapX);
    float fz = heightMapZ - std::floor(heightMapZ);

    // Sample the four corner heights
    float h00 = heightMap[x0][z0];  // bottom-left
    float h10 = heightMap[x1][z0];  // bottom-right
    float h01 = heightMap[x0][z1];  // top-left
    float h11 = heightMap[x1][z1];  // top-right

    // Bilinear interpolation
    // First interpolate along X axis
    float h0 = h00 * (1.0f - fx) + h10 * fx;  // bottom edge
    float h1 = h01 * (1.0f - fx) + h11 * fx;  // top edge

    // Then interpolate along Z axis
    float height = h0 * (1.0f - fz) + h1 * fz;

    return height;
}

glm::vec3 HeightMapGenerator::getNormalAt(float worldX, float worldZ, float epsilon) {
    float hL = getHeightAt(worldX - epsilon, worldZ);
    float hR = getHeightAt(worldX + epsilon, worldZ);
    float hD = getHeightAt(worldX, worldZ - epsilon);
    float hU = getHeightAt(worldX, worldZ + epsilon);

    float dhdx = (hR - hL) / (2.0f * epsilon);
    float dhdz = (hU - hD) / (2.0f * epsilon);

    return glm::normalize(glm::vec3(-dhdx, 1.0f, -dhdz));
}

void HeightMapGenerator::laplacianSmooth(std::vector<std::vector<float>>& heightMap, int iterations,
                                         float lambda) {
    int rows = heightMap.size();
    int cols = heightMap[0].size();
    std::vector<std::vector<float>> smoothed = heightMap;

    for (int iter = 0; iter < iterations; iter++) {
        for (int i = 1; i < rows - 1; i++) {
            for (int j = 1; j < cols - 1; j++) {
                double neighborAverage = (smoothed[i - 1][j] + smoothed[i + 1][j] +
                                          smoothed[i][j - 1] + smoothed[i][j + 1]) /
                                         4.0;
                heightMap[i][j] += lambda * (neighborAverage - smoothed[i][j]);
            }
        }
        smoothed = heightMap;
    }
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
