#include "TerrainMeshGenerator.hpp"

#include "TriangleEntityBuilder.hpp"
#include "collision/shapes/Triangle.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/TerrainConfig.hpp"
#include "rendering/ComputeShader.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Model.hpp"
#include "rendering/Texture.hpp"
#include "rendering/TextureManager.hpp"

void TerrainMeshGenerator::generateSeed() {
    this->currentSeed = TerrainConfig::seed;
}

TerrainMeshGenerator::TerrainMeshGenerator() {
    generateSeed();
    heightMapGenerator = new HeightMapGenerator(currentSeed);
}

TerrainMeshData TerrainMeshGenerator::calculateMeshData(const std::vector<glm::vec3>& vertices,
                                                        int minX, int minZ, int maxX, int maxZ,
                                                        glm::ivec2 gridCoords) {
    TerrainMeshData meshData;

    meshData.gridCoords = gridCoords;

    meshData.minX = minX;
    meshData.minZ = minZ;
    meshData.maxX = maxX;
    meshData.maxZ = maxZ;

    std::vector<unsigned int> stripIndices = generateStripIndices();
    std::vector<unsigned int> quadIndices = generateQuadIndices();

    generateHeightMap(meshData, minX, minZ, maxX, maxZ);

    Texture* detailNormal = Textures.getTextureAs("normalDetail", "normalDetail");
    detailNormal->setUniform("normalDetail");
    Texture* terrainAlbedo = Textures.getTextureAs("terrain_albedo", "terrain_albedo");
    terrainAlbedo->setUniform("terrain_albedo");

    meshData.textures = {detailNormal, terrainAlbedo};

    meshData.meshVertices.reserve(vertices.size());

    for (size_t i = 0; i < vertices.size(); i++) {
        meshData.meshVertices.emplace_back(glm::vec4(vertices[i], 1.0f), glm::vec3(0.f),
                                           glm::vec3(0.f), glm::vec3(0.f), glm::vec3(0.f));
    }

    meshData.indices = TerrainConfig::useTriangleStrips ? stripIndices : quadIndices;

    meshData.triangles = generateTerrainTriangles(vertices);

    return meshData;
}

std::unique_ptr<Model> TerrainMeshGenerator::createModelFromMeshData(TerrainMeshData& meshData) {
    std::vector<GLuint> textures = generateHeightMapTextures(
        meshData.normalHeightMap, meshData.minHeight, meshData.maxHeight, meshData.minX,
        meshData.minZ, meshData.maxX, meshData.maxZ, TerrainConfig::triangleCount);

    Texture* normalMap =
        new Texture2D(textures[0], "generatedNormalMap", "2D", "generatedNormalMap");
    Texture* tangentMap =
        new Texture2D(textures[1], "generatedTangentMap", "2D", "generatedTangentMap");
    Texture* bitangentMap =
        new Texture2D(textures[2], "generatedBitangentMap", "2D", "generatedBitangentMap");

    meshData.textures.push_back(normalMap);
    meshData.textures.push_back(tangentMap);
    meshData.textures.push_back(bitangentMap);

    std::unique_ptr<Model> terrainModel =
        std::make_unique<Model>(meshData.meshVertices, meshData.indices, meshData.textures);

    terrainModel->min[0] = meshData.minX;
    terrainModel->min[1] = meshData.minHeight;
    terrainModel->min[2] = meshData.minZ;
    terrainModel->max[0] = meshData.maxX;
    terrainModel->max[1] = meshData.maxHeight;
    terrainModel->max[2] = meshData.maxZ;

    terrainModel->useTriangleStrips(TerrainConfig::useTriangleStrips);

    return std::move(terrainModel);
}

TerrainMeshData TerrainMeshGenerator::generateMeshData(int gridSize, int minX, int maxX, int minZ,
                                                       int maxZ, glm::ivec2 gridCoords) {
    std::vector<glm::vec3> vertices = generateVertices(minX, maxX, minZ, maxZ);

    TerrainMeshData meshData = calculateMeshData(vertices, minX, minZ, maxX, maxZ, gridCoords);

    return meshData;
}

void TerrainMeshGenerator::generateHeightMap(TerrainMeshData& data, int minX, int minZ, int maxX,
                                             int maxZ) {
    int chunkWidth = maxX - minX;
    int chunkHeight = maxZ - minZ;

    data.normalHeightMap.resize((TerrainConfig::triangleCount + 3) *
                                (TerrainConfig::triangleCount + 3));

    data.heightMap2D.resize(TerrainConfig::triangleCount + 3);
    for (auto& row : data.heightMap2D) {
        row.resize(TerrainConfig::triangleCount + 3);
    }

    if (heightMapGenerator->perlinNoise.seed != TerrainConfig::seed) {
        heightMapGenerator->perlinNoise.setSeed(TerrainConfig::seed);
    }

    for (int z = -1; z <= TerrainConfig::triangleCount + 1; z++) {
        for (int x = -1; x <= TerrainConfig::triangleCount + 1; x++) {
            float t_x = static_cast<float>(x) / TerrainConfig::triangleCount;
            float t_z = static_cast<float>(z) / TerrainConfig::triangleCount;
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            float height = heightMapGenerator->getHeightAt(posX, posZ);
            data.normalHeightMap[(x + 1) + (z + 1) * (TerrainConfig::triangleCount + 3)] = height;
            data.heightMap2D[x + 1][z + 1] = height;
            if (height < data.minHeight) data.minHeight = height;
            if (height > data.maxHeight) data.maxHeight = height;
        }
    }
}

std::vector<float> TerrainMeshGenerator::generateWorldHeightMap(int resolution, int minX, int minZ,
                                                                int maxX, int maxZ) {
    std::vector<float> heightMap((resolution + 3) * (resolution + 3));

    if (heightMapGenerator->perlinNoise.seed != TerrainConfig::seed) {
        heightMapGenerator->perlinNoise.setSeed(TerrainConfig::seed);
    }

    for (int z = -1; z <= resolution + 1; z++) {
        for (int x = -1; x <= resolution + 1; x++) {
            float t_x = static_cast<float>(x) / resolution;
            float t_z = static_cast<float>(z) / resolution;
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            heightMap[(x + 1) + (z + 1) * (resolution + 3)] =
                heightMapGenerator->getHeightAt(posX, posZ);
        }
    }

    return heightMap;
}

std::vector<GLuint> TerrainMeshGenerator::generateHeightMapTextures(
    const std::vector<float>& heightMap, float minHeight, float maxHeight, int minX, int minZ,
    int maxX, int maxZ, int resolution) {
    GLuint heightMapTexture;
    int chunkWidth = maxX - minX;
    int chunkHeight = maxZ - minZ;

    int heightMapSize = resolution + 3;
    int normalMapSize = resolution;

    glGenTextures(1, &heightMapTexture);

    glBindTexture(GL_TEXTURE_2D, heightMapTexture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, heightMapSize, heightMapSize, 0, GL_RED, GL_FLOAT,
                 heightMap.data());

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    GLuint normalMapTexture;
    glGenTextures(1, &normalMapTexture);

    glBindTexture(GL_TEXTURE_2D, normalMapTexture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, normalMapSize, normalMapSize, 0, GL_RGBA, GL_FLOAT,
                 nullptr);

    // Set texture wrapping
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // No mipmaps: the compute shader only ever writes mip level 0, so generating mips here (before
    // that write happens) would just bake in stale/garbage data at every level above 0.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLuint tangentMapTexture;
    glGenTextures(1, &tangentMapTexture);
    glBindTexture(GL_TEXTURE_2D, tangentMapTexture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, normalMapSize, normalMapSize, 0, GL_RGBA, GL_FLOAT,
                 nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    GLuint bitangentMapTexture;
    glGenTextures(1, &bitangentMapTexture);
    glBindTexture(GL_TEXTURE_2D, bitangentMapTexture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, normalMapSize, normalMapSize, 0, GL_RGBA, GL_FLOAT,
                 nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    ComputeShader* compute = Display.getNormalMapShader();

    compute->use();

    compute->setFloat("heightScale", 1.0f);
    compute->setVec2("worldMin", glm::vec2(minX, minZ));
    compute->setVec2("worldMax", glm::vec2(maxX, maxZ));
    compute->setInt("heightfield", 0);

    glActiveTexture(GL_TEXTURE0);

    glBindTexture(GL_TEXTURE_2D, heightMapTexture);

    glBindImageTexture(1, normalMapTexture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(2, tangentMapTexture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(3, bitangentMapTexture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);

    const int WORK_GROUP_SIZE = 2;
    int groupsX = (normalMapSize + WORK_GROUP_SIZE - 1) / WORK_GROUP_SIZE;
    int groupsY = (normalMapSize + WORK_GROUP_SIZE - 1) / WORK_GROUP_SIZE;

    compute->dispatch(groupsX, groupsY);

    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    glDeleteTextures(1, &heightMapTexture);

    return std::vector<GLuint>{normalMapTexture, tangentMapTexture, bitangentMapTexture};
}

std::vector<TriangleEntityBuilder> TerrainMeshGenerator::generateTerrainTriangles(
    const std::vector<glm::vec3>& vertices) {
    // Grid of [2 * numRows][numCols] where each pair of rows corresponds to the two triangles per
    // quad row
    // Could be expensive to pre-allocate all these entt::null values, consider a flatenedt array

    std::vector<TriangleEntityBuilder> triangles;

    // triangleGrid contains 2 rows per single row of triangles. Each pair represents a single quad
    // from triangles.

    const float DEGENERATE_AREA_EPS = 0.00005f;  // tune based on your terrain scale

    int rowWidth = TerrainConfig::triangleCount + 1;

    for (int z = 0; z < TerrainConfig::triangleCount; z++) {
        for (int x = 0; x < TerrainConfig::triangleCount; x++) {
            // First triangle of the quad

            int topLeft = z * rowWidth + x;
            int topRight = z * rowWidth + (x + 1);
            int bottomLeft = (z + 1) * rowWidth + x;
            int bottomRight = (z + 1) * rowWidth + (x + 1);

            glm::vec3 v1 = vertices[topLeft];
            glm::vec3 v2 = vertices[topRight];
            glm::vec3 v3 = vertices[bottomLeft];

            glm::vec3 edge1 = v2 - v1;
            glm::vec3 edge2 = v3 - v1;
            float area = 0.5f * glm::length(glm::cross(edge1, edge2));
            if (area < DEGENERATE_AREA_EPS) {
                continue;
            } else {
                TriangleEntityBuilder entity;
                // Vertex order swapped (v3, v2 instead of v2, v3) so cross(edge1, edge2) in
                // Triangle::defineBoundingVolume yields an upward-facing normal for this
                // grid winding — topLeft->topRight->bottomLeft is CW from above and produces
                // -Y otherwise.
                entity.addData(v1, v3, v2, topLeft, bottomLeft, topRight);
                triangles.push_back(entity);
            }

            // Second triangle of the quad

            v1 = vertices[bottomLeft];
            v2 = vertices[topRight];
            v3 = vertices[bottomRight];
            edge1 = v2 - v1;
            edge2 = v3 - v1;
            area = 0.5f * glm::length(glm::cross(edge1, edge2));
            if (area < DEGENERATE_AREA_EPS) {
                continue;
            } else {
                TriangleEntityBuilder entity;
                // Same winding fix as the first triangle above.
                entity.addData(v1, v3, v2, bottomLeft, bottomRight, topRight);
                triangles.push_back(entity);
            }
        }
    }

    // Clean up the temporary grid
    return triangles;
}

std::vector<glm::vec3> TerrainMeshGenerator::generateVertices(int minX, int maxX, int minZ,
                                                              int maxZ) {
    std::vector<glm::vec3> vertices;

    auto smallNoise = [](float x, float z, float amplitude, float frequency) {
        return amplitude * sinf(x * frequency) * cosf(z * frequency);
    };

    for (int z = 0; z <= TerrainConfig::triangleCount; z++) {
        for (int x = 0; x <= TerrainConfig::triangleCount; x++) {
            float t_x = static_cast<float>(x) / TerrainConfig::triangleCount;
            float t_z = static_cast<float>(z) / TerrainConfig::triangleCount;
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            float height = heightMapGenerator->getHeightAt(posX, posZ) +
                           smallNoise(x + minX, z + minZ, 0.00002f, 5.0f);

            glm::vec3 vertex = glm::vec3(posX, height, posZ);
            vertices.emplace_back(vertex);
        }
    }

    return vertices;
}

std::vector<unsigned int> TerrainMeshGenerator::generateStripIndices() {
    std::vector<unsigned int> stripIndices;

    int rowVertices = TerrainConfig::triangleCount + 1;

    for (int z = 0; z < TerrainConfig::triangleCount; ++z) {
        // Add the row strip
        for (int x = 0; x <= TerrainConfig::triangleCount; ++x) {
            stripIndices.push_back((z + 0) * rowVertices + x);  // top row
            stripIndices.push_back((z + 1) * rowVertices + x);  // bottom row
        }

        // Add two degenerate triangles (if not the last row)
        if (z < TerrainConfig::triangleCount - 1) {
            stripIndices.push_back(
                (z + 1) * rowVertices +
                TerrainConfig::triangleCount);  // repeat last vertex of current strip
            stripIndices.push_back((z + 1) * rowVertices + 0);  // first vertex of next strip
        }
    }

    return std::move(stripIndices);
}

std::vector<unsigned int> TerrainMeshGenerator::generateQuadIndices() {
    std::vector<unsigned int> quadIndices;

    for (int z = 0; z < TerrainConfig::triangleCount; z++) {
        for (int x = 0; x < TerrainConfig::triangleCount; x++) {
            unsigned int topLeft = z * (TerrainConfig::triangleCount + 1) + x;
            unsigned int topRight = topLeft + 1;
            unsigned int bottomLeft = (z + 1) * (TerrainConfig::triangleCount + 1) + x;
            unsigned int bottomRight = bottomLeft + 1;

            // First triangle
            quadIndices.push_back(topLeft);
            quadIndices.push_back(bottomLeft);
            quadIndices.push_back(topRight);

            // Second triangle
            quadIndices.push_back(topRight);
            quadIndices.push_back(bottomLeft);
            quadIndices.push_back(bottomRight);
        }
    }

    return quadIndices;
}

std::vector<glm::vec2> TerrainMeshGenerator::generateNormalizedUVs(
    const std::vector<glm::vec3>& vertices) {
    std::vector<glm::vec2> uvCoordinates;
    uvCoordinates.reserve(vertices.size());

    for (int z = 0; z <= TerrainConfig::triangleCount; z++) {
        for (int x = 0; x <= TerrainConfig::triangleCount; x++) {
            float u = (float)x / (float)TerrainConfig::triangleCount;  // 0.0 to 1.0
            float v = (float)z / (float)TerrainConfig::triangleCount;  // 0.0 to 1.0
            uvCoordinates.push_back(glm::vec2(u, v));
        }
    }

    return uvCoordinates;
}