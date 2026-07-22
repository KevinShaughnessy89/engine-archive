#include "HeightMapGenerator.hpp"

#include "Biomes.hpp"
#include "EnvironmentState.hpp"
#include "rendering/DebugState.hpp"

HeightMapGenerator::HeightMapGenerator(uint32_t seed) {
    float maxHeight = -std::numeric_limits<float>::max();
    float minHeight = std::numeric_limits<float>::max();
    PerlinNoise::setSeed(seed);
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
    // tanh gain spreads the normalized perlin so biome targets out near +-0.9 stay reachable.
    float moisture = std::tanh(2.5f * generateOctaveNoise(worldX, worldZ, 1, 0.0002f, 1.0f, 1.0f,
                                                          1.0f, &PerlinNoise::perlin2D));
    float temperature = std::tanh(2.5f * generateOctaveNoise(worldX, worldZ, 1, 0.0001f, 1.0f, 1.0f,
                                                             1.0f, &PerlinNoise::perlin2D));

    std::vector<float> weights(biomes.size());
    float totalWeight = 0.0f;
    for (int i = 0; i < biomes.size(); i++) {
        float distance = glm::distance(glm::vec2(moisture, temperature),
                                       glm::vec2(biomes[i].targetX, biomes[i].targetZ));
        float sigma = 0.35f;  // tighter than old 0.5 -- mountain amplitude bled through wide tails
        weights[i] = std::exp(-(distance * distance) / (2.0f * sigma * sigma));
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

    float warpX = worldX + generateOctaveNoise(worldX, worldZ, 2, DebugState::warpFrequency, 0.5f,
                                               2.0f, 1.0f, &PerlinNoise::perlin2D) *
                               DebugState::warpStrength;
    float warpZ = worldZ + generateOctaveNoise(worldX + 5000.0f, worldZ + 5000.0f, 2,
                                               DebugState::warpFrequency, 0.5f, 2.0f, 1.0f,
                                               &PerlinNoise::perlin2D) *
                               DebugState::warpStrength;

    // Macro relief: biome-blended fBm. This is the uplift base the erosion pass will carve.
    float macro = generateOctaveNoiseSmooth(warpX, warpZ, finalOctaves, finalMacroFrequency,
                                            std::min(finalPersistence, 0.5f), finalLacunarity, 1.0f,
                                            &PerlinNoise::perlin2D);

    // Micro detail, slope-budgeted so its amplitude can't out-slope its own wavelength.
    float micro = generateOctaveNoise(warpX, warpZ, 2, finalMicroFrequency, 0.5f, 2.0f, 1.0f,
                                      &PerlinNoise::perlin2D);
    float detailAmplitude =
        std::min(finalDetailAmplitude, DebugState::detailSlopeBudget / finalMicroFrequency);

    float h = macro * finalMacroAmplitude + micro * detailAmplitude;

    if (h < EnvironmentState::globalMinHeight) EnvironmentState::globalMinHeight = h;
    if (h > EnvironmentState::globalMaxHeight) EnvironmentState::globalMaxHeight = h;

    return h;
}

// Pre-ridge implementation preserved verbatim 2026-07-22 as a reference/fallback -- no callers.
float HeightMapGenerator::getHeightAtLegacy(float worldX, float worldZ) {
    float moisture =
        generateOctaveNoise(worldX, worldZ, 1, 0.0002f, 1.0f, 1.0f, 1.0f, &PerlinNoise::perlin2D);
    float temperature =
        generateOctaveNoise(worldX, worldZ, 1, 0.0001f, 1.0f, 1.0f, 1.0f, &PerlinNoise::perlin2D);

    std::vector<float> weights(biomes.size());
    float totalWeight = 0.0f;
    for (int i = 0; i < biomes.size(); i++) {
        float distance = glm::distance(glm::vec2(moisture, temperature),
                                       glm::vec2(biomes[i].targetX, biomes[i].targetZ));
        float sigma = 0.5f;  // tune this — smaller = sharper regions
        weights[i] = std::exp(-(distance * distance) / (2.0f * sigma * sigma));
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

    float warpX = worldX + generateOctaveNoise(worldX, worldZ, 2, DebugState::warpFrequency, 0.5f,
                                               2.0f, 1.0f, &PerlinNoise::perlin2D) *
                               DebugState::warpStrength;
    float warpZ = worldZ + generateOctaveNoise(worldX + 5000.0f, worldZ + 5000.0f, 2,
                                               DebugState::warpFrequency, 0.5f, 2.0f, 1.0f,
                                               &PerlinNoise::perlin2D) *
                               DebugState::warpStrength;

    float macroShape =
        generateOctaveNoise(warpX, warpZ, int(finalOctaves), finalMacroFrequency, finalPersistence,
                            finalLacunarity, 1.0f, &PerlinNoise::perlin2D);

    // Detail noise deliberately uses its own small, fixed octave stack rather than the macro
    // shape's finalOctaves/finalLacunarity -- reusing a mountain biome's aggressive lacunarity
    // (2.0-2.2 over 4-5 octaves) compounded microFrequency into a genuinely high-frequency ridged
    // signal that read as spikier than the macro shape despite its much smaller amplitude.
    constexpr int microOctaves = 2;
    constexpr float microPersistence = 0.5f;
    constexpr float microLacunarity = 2.0f;
    float microDetail =
        generateOctaveNoise(warpX, warpZ, microOctaves, finalMicroFrequency, microPersistence,
                            microLacunarity, 1.0f, &PerlinNoise::perlin2D);

    // float ridgeShape = generateOctaveNoise(warpX, warpZ, 1,
    // finalMacroFrequency, 1.0f, 1.0f, 1.0f,
    //                                        &PerlinNoise::ridgeNoise);

    // Confine detail to areas near macro peaks (t -> 1) so slopes/valleys stay smooth while
    // peaks keep their full ruggedness and height -- pow(t, exponent) is ~0 away from peaks and
    // ramps to 1 right at them, tunable live via DebugState::detailFalloffExponent.
    float peakT = std::clamp((macroShape + 1.0f) * 0.5f, 0.0f, 1.0f);
    float detailEnvelope = std::pow(peakT, DebugState::detailFalloffExponent);

    float macroHeight =
        macroShape * finalMacroAmplitude + microDetail * finalDetailAmplitude * detailEnvelope;

    // float macroRidgeHeight = ridgeShape * finalMacroAmplitude + microDetail *
    // finalDetailAmplitude;

    float maxPossibleHeight = finalMacroAmplitude + finalDetailAmplitude;

    float t =
        std::clamp((macroHeight + maxPossibleHeight) / (2.0f * maxPossibleHeight), 0.0f, 1.0f);

    float h = macroHeight;

    float normalized = (h + maxPossibleHeight) / (2.0f * maxPossibleHeight);
    float redistributed = std::pow(normalized, DebugState::heightRedistributionExponent);
    h = redistributed * (2.0f * maxPossibleHeight) - maxPossibleHeight;

    if (h < EnvironmentState::globalMinHeight) EnvironmentState::globalMinHeight = h;
    if (h > EnvironmentState::globalMaxHeight) EnvironmentState::globalMaxHeight = h;

    return h;
}

float HeightMapGenerator::generateOctaveNoise(float x, float z, int octaves, float baseFrequency,
                                              float persistence, float lacunarity, float amplitude,
                                              float (*noiseFn)(float, float)) {
    float total = 0.0f;
    float frequency = baseFrequency;
    float maxValue = 0.0f;  // Used for normalizing result to [-1, 1]

    for (int i = 0; i < octaves; i++) {
        float rawX = x;
        float rawZ = z;

        float scaledX = rawX * frequency;
        float scaledZ = rawZ * frequency;

        float rawNoise = noiseFn(scaledX, scaledZ);

        float scaledNoise = rawNoise * amplitude;

        total += scaledNoise;

        maxValue += amplitude;

        amplitude *= persistence;

        frequency *= lacunarity;
    }

    float result = total / maxValue;
    return result;
}

// Fades in a fractional last octave so the biome-blended octave count varies without seams.
float HeightMapGenerator::generateOctaveNoiseSmooth(float x, float z, float octaves,
                                                    float baseFrequency, float persistence,
                                                    float lacunarity, float amplitude,
                                                    float (*noiseFn)(float, float)) {
    int fullOctaves = static_cast<int>(octaves);
    float lastOctaveFade = octaves - fullOctaves;
    float total = 0.0f;
    float frequency = baseFrequency;
    float maxValue = 0.0f;

    for (int i = 0; i < fullOctaves; i++) {
        total += noiseFn(x * frequency, z * frequency) * amplitude;
        maxValue += amplitude;
        amplitude *= persistence;
        frequency *= lacunarity;
    }

    if (lastOctaveFade > 0.0f) {
        total += noiseFn(x * frequency, z * frequency) * amplitude * lastOctaveFade;
        maxValue += amplitude * lastOctaveFade;
    }

    return maxValue > 0.0f ? total / maxValue : 0.0f;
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
