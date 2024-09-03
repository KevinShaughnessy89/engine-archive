#include "TerrainTriangleGeneratorTriangleGenerator.h"

uint8_t TerrainTriangleGenerator::perm[TerrainTriangleGenerator::PERM_SIZE];
uint32_t TerrainTriangleGenerator::seed = 0;


void generate() {
    generateHeightMap();
    laplacianSmooth(25, 0.50f); 
    generateMesh();

}

void TerrainTriangleGenerator::initPermutationTable() {
    std::mt19937 gen(seed);
    std::uniform_int_distribution<> dis(0, PERM_SIZE - 1);
    for (int i = 0; i < PERM_SIZE; i++) {
        perm[i] = static_cast<uint8_t>(dis(gen));
    }
}


float TerrainTriangleGenerator::octavePerlin2D(float x, float z, int octaves, float persistence, float lacunarity) {

    float total = 0.0f;
    float frequency = 0.1f; // good for a small range around 1
    float amplitude = 10.0f;
    float maxValue = 0.0f;

    for (int i = 0; i < octaves; i++) {
        total += (perlin2D(x * frequency, z * frequency) * 0.5 + 0.5f) * amplitude * scale;
        maxValue += amplitude;  
        amplitude *= persistence;
        frequency *= lacunarity;
    }
    return total / maxValue;
}

void TerrainTriangleGenerator::generateHeightMap() {
    int octaves = 6; // 5 or 6 (five flatter than 6)
    float persistence = 0.5f;
    float lacunarity = 0.5f; // best to keep below 1
    float noiseScale = 1.0f;  // Adjust this to change the "zoom" level of the noise    // Increase the size of the heightMap
    heightMap.resize(width + 1, std::vector<float>(depth + 1, 0.0f));

    for (int localZ = 0; localZ <= depth; ++localZ) {
        for (int localX = 0; localX <= width; ++localX) {
            // Keep x and z as is, just divide by resolution to maintain the same overall scale
            float worldX = (minX + localX) / resolution * noiseScale;
            float worldZ = (minZ + localZ) / resolution * noiseScale;

            float noiseValue = octavePerlin2D(worldX, worldZ, octaves, persistence, lacunarity) * scale;

            heightMap[localX][localZ] = noiseValue;

            if (heightMap[localX][localZ] > maxHeight) {
                maxHeight = heightMap[localX][localZ];
            }
            if (heightMap[localX][localZ] < minHeight) {
                minHeight = heightMap[localX][localZ];
            }
        }
    }
}


void TerrainTriangleGenerator::generateMesh() {

    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {
            float t_x = static_cast<float>(x) / (triangleCount - 1);
            float t_z = static_cast<float>(z) / (triangleCount - 1);
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            float posY = heightMapAt(posX, posZ);
            glm::vec3 vertex = glm::vec3(posX, posY, posZ);
            vertices.push_back(vertex);
        }
    }

    for (int z = 0; z <= triangleCount - 1; z++) {
        if (z > 0) {
            indices.push_back(z * triangleCount); // 150 - 300
        }
        for (int x = 0; x <= triangleCount; x++) {
            indices.push_back((z * triangleCount + x));
            indices.push_back(((z + 1) * triangleCount + x)); 
        }
        
        if (z < triangleCount - 2) { // start and end of each row have their own degen triangle
            indices.push_back((z + 1) * triangleCount + (triangleCount - 1)); // 449

        }
    }
}
 
float TerrainTriangleGenerator::heightMapAt(float x, float z) { // input is world coordinates
    // Normalize the world coordinates to [0, 1]
    float normalizedX = (x - minX) / (maxX - minX);
    float normalizedZ = (z - minZ) / (maxZ - minZ);
    
    // Convert normalized coordinates to height map indices
    int heightMapX = static_cast<int>(normalizedX * (heightMap.size() - 1));
    int heightMapZ = static_cast<int>(normalizedZ * (heightMap[0].size() - 1));
    
    heightMapX = std::clamp(heightMapX, 0, static_cast<int>(heightMap.size() - 1));
    heightMapZ = std::clamp(heightMapZ, 0, static_cast<int>(heightMap[0].size() - 1));
    
    return heightMap[heightMapZ][heightMapX];
}

float TerrainTriangleGenerator::smoothstep(float t) {
    return t * t * (3 - 2 * t);
} 

float TerrainTriangleGenerator::lerp(float a, float b, float t) {
    return a + t * (b - a);
}

float TerrainTriangleGenerator::fade(float t) {
    return t * t * t * (t * (t * 6 - 15) + 10);
}

// optimized approach to producing gradients. Uses bitwise operations to create
// psuedo random gradients without direction vectors.
float TerrainTriangleGenerator::grad(int hash, float x, float z) const {
    int h = hash & 3;
    float u = h < 2 ? x : z;
    float v = h < 2 ? z : x;
    return ((h & 1) ? -u : u) + ((h & 2) ? -2.0f * v : 2.0f * v);
}

void TerrainTriangleGenerator::setSeed(uint32_t newSeed) {
    seed = newSeed;
}

float TerrainTriangleGenerator::perlin2D(float x, float z) {
    int X = static_cast<int>(std::floor(x)) & 255;
    int Z = static_cast<int>(std::floor(z)) & 255;

    x -= std::floor(x);
    z -= std::floor(z);

    float u = fade(x);
    float w = fade(z);

    int A  = perm[X] + Z;
    int AA = perm[A];
    int AB = perm[A + 1];
    int B  = perm[X + 1] + Z;
    int BA = perm[B];
    int BB = perm[B + 1];

    return lerp(w, lerp(u, grad(perm[AA], x, z),
                            grad(perm[BA], x-1, z)),
                    lerp(u, grad(perm[AB], x, z-1),
                            grad(perm[BB], x-1, z-1)));
}

float cubicInterpolate(float p0, float p1, float p2, float p3, float t) {
    float a0 = p3 - p2 - p0 + p1;
    float a1 = p0 - p1 - a0;
    float a2 = p2 - p0;
    float a3 = p1;
    return a0 * t * t * t + a1 * t * t + a2 * t + a3;
}

void TerrainTriangleGenerator::laplacianSmooth(int iterations, float lambda) {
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

