#define ENABLE_LOGGING

#include "TerrainMeshGenerator.hpp"

#include "common/log.hpp"
#include "core/Core.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/Terrain.hpp"
#include "environment/TerrainTriangle.hpp"
#include "rendering/AssetFilePath.hpp"
#include "rendering/ComputeShader.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Model.hpp"
#include "rendering/Texture.hpp"
#include "rendering/TextureManager.hpp"

void TerrainMeshGenerator::generateSeed() {
    this->currentSeed = static_cast<uint32_t>(std::time(nullptr));
}

TerrainMeshGenerator::TerrainMeshGenerator(int triangleCount, bool useTriangleStrips)
    : triangleCount(triangleCount), useTriangleStrips(useTriangleStrips) {
    generateSeed();
    heightMapGenerator = new HeightMapGenerator(currentSeed);
}

TerrainMeshData TerrainMeshGenerator::calculateMeshData(
    const std::vector<TerrainTriangle*>& terrainTriangles, const std::vector<glm::vec3>& vertices,
    const std::vector<std::vector<float>>& heightMap, int minX, int minZ, int maxX, int maxZ) {
    TerrainMeshData meshData;

    meshData.minX = minX;
    meshData.minZ = minZ;
    meshData.maxX = maxX;
    meshData.minZ = minZ;

    std::vector<unsigned int> stripIndices = generateStripIndices();
    std::vector<unsigned int> quadIndices = generateQuadIndices();
    std::vector<glm::vec3> smoothNormals = calculateSmoothNormals(terrainTriangles);
    std::vector<glm::vec2> uvCoordinates = generateNormalizedUVs(vertices);
    std::vector<glm::vec3> tangents = calculateTangents(quadIndices, vertices, uvCoordinates);
    std::vector<glm::vec3> bitangents =
        calculateBitangents(tangents, vertices, quadIndices, uvCoordinates, smoothNormals);

    generateHeightMap(meshData, minX, minZ, maxX, maxZ);

    GLuint biomeMapTexture = this->heightMapGenerator->biomeMapGenerator.getBiomeTexture();
    Texture* biomeTexture = new Texture2D(biomeMapTexture, "biomeTexture", "2D", "");
    Textures.addTexture("biomeMapTexture", biomeTexture);

    Texture* detailNormalDirt = Textures.getTextureAs("normal_dirt", "detailNormalDirt");
    Texture* detailNormalGrass = Textures.getTextureAs("normal_grass", "detailNormalGrass");

    meshData.textures = {biomeTexture, detailNormalDirt, detailNormalGrass};

    OrthogonalizeAndNormalizeTBN(smoothNormals, tangents, bitangents);

    meshData.meshVertices.reserve(vertices.size());

    for (size_t i = 0; i < vertices.size(); i++) {
        meshData.meshVertices.emplace_back(glm::vec4(vertices[i], 1.0f), smoothNormals[i],
                                           uvCoordinates[i], tangents[i], bitangents[i]);
    }

    meshData.indices = useTriangleStrips ? stripIndices : quadIndices;

    meshData.triangles = terrainTriangles;

    return meshData;
}

Model* TerrainMeshGenerator::createModelFromMeshData(TerrainMeshData& meshData) {
    GLuint normalMapTexture = generateHeightMapTexture(meshData.normalHeightMap, meshData.minX,
                                                       meshData.minZ, meshData.maxX, meshData.maxZ);

    Texture* normalMap = new Texture2D(normalMapTexture, "generatedNormalMap", "2D", "");
    meshData.textures.push_back(normalMap);
    Model* terrainModel = new Model(meshData.meshVertices, meshData.indices, meshData.textures);

    terrainModel->useTriangleStrips(useTriangleStrips);

    return terrainModel;
}

TerrainMeshData TerrainMeshGenerator::generateMeshData(int gridSize, int minX, int maxX, int minZ,
                                                       int maxZ) {
    auto heightMap = this->heightMapGenerator->generateHeightMap(gridSize, minX, minZ);

    std::vector<glm::vec3> vertices = generateVertices(heightMap, minX, maxX, minZ, maxZ);

    std::vector<TerrainTriangle*> terrainTriangles = generateTerrainTriangles(vertices);

    TerrainMeshData meshData =
        calculateMeshData(terrainTriangles, vertices, heightMap, minX, minZ, maxX, maxZ);

    return meshData;
}

void TerrainMeshGenerator::generateHeightMap(TerrainMeshData& data, int minX, int minZ, int maxX,
                                             int maxZ) {
    int chunkWidth = maxX - minX;
    int chunkHeight = maxZ - minZ;

    data.normalHeightMap.resize((chunkWidth + 2) * (chunkHeight + 2));

    data.heightMap2D.resize(chunkWidth + 2);
    for (auto& row : data.heightMap2D) {
        row.resize(chunkWidth + 2);
    }

    for (int x = 0; x <= chunkWidth + 1; x++) {
        for (int z = 0; z <= chunkHeight + 1; z++) {
            int worldX = x + minX;
            int worldZ = z + minZ;

            float height = heightMapGenerator->getHeightAt(worldX, worldZ);
            data.normalHeightMap[x + z * (chunkWidth + 2)] = height;
            data.heightMap2D[x][z] = height;
        }
    }
}

GLuint TerrainMeshGenerator::generateHeightMapTexture(const std::vector<float>& heightMap, int minX,
                                                      int minZ, int maxX, int maxZ) {
    GLuint heightMapTexture;
    int chunkWidth = maxX - minX;
    int chunkHeight = maxZ - minZ;

    int heightMapSize = chunkWidth + 2;

    glGenTextures(1, &heightMapTexture);
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glGenTextures error: " << err << std::endl;

    glBindTexture(GL_TEXTURE_2D, heightMapTexture);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glBindTexture error: " << err << std::endl;

    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, heightMapSize, heightMapSize, 0, GL_RED, GL_FLOAT,
                 heightMap.data());
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glTexImage2D (heightMap) error: " << err << std::endl;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glTexParameteri MIN_FILTER error: " << err << std::endl;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glTexParameteri MAG_FILTER error: " << err << std::endl;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glTexParameteri WRAP_S error: " << err << std::endl;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glTexParameteri WRAP_T error: " << err << std::endl;

    GLuint normalMapTexture;
    glGenTextures(1, &normalMapTexture);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glGenTextures (normalMap) error: " << err << std::endl;

    glBindTexture(GL_TEXTURE_2D, normalMapTexture);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glBindTexture (normalMap) error: " << err << std::endl;

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, chunkWidth, chunkWidth, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 nullptr);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glTexImage2D (normalMap) error: " << err << std::endl;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    err = glGetError();
    if (err != GL_NO_ERROR)
        std::cerr << "glTexParameteri MIN_FILTER (normalMap) error: " << err << std::endl;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    err = glGetError();
    if (err != GL_NO_ERROR)
        std::cerr << "glTexParameteri MAG_FILTER (normalMap) error: " << err << std::endl;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    err = glGetError();
    if (err != GL_NO_ERROR)
        std::cerr << "glTexParameteri WRAP_S (normalMap) error: " << err << std::endl;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    err = glGetError();
    if (err != GL_NO_ERROR)
        std::cerr << "glTexParameteri WRAP_T (normalMap) error: " << err << std::endl;

    ComputeShader* compute = Display.getNormalMapShader();

    compute->use();
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "compute->use() error: " << err << std::endl;

    compute->setFloat("heightScale", 1.0f);
    compute->setVec2("texelSize", glm::vec2(1.0f / heightMapSize, 1.0f / heightMapSize));
    compute->setInt("heightfield", 0);

    glActiveTexture(GL_TEXTURE0);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glActiveTexture error: " << err << std::endl;

    glBindTexture(GL_TEXTURE_2D, heightMapTexture);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glBindTexture (active) error: " << err << std::endl;

    glBindImageTexture(1, normalMapTexture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glBindImageTexture error: " << err << std::endl;

    const int WORK_GROUP_SIZE = 8;
    int groupsX = (chunkWidth + WORK_GROUP_SIZE - 1) / WORK_GROUP_SIZE;
    int groupsY = (chunkWidth + WORK_GROUP_SIZE - 1) / WORK_GROUP_SIZE;

    compute->dispatch(groupsX, groupsY);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "compute->dispatch error: " << err << std::endl;

    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glMemoryBarrier error: " << err << std::endl;

    glDeleteTextures(1, &heightMapTexture);
    err = glGetError();
    if (err != GL_NO_ERROR) std::cerr << "glDeleteTextures error: " << err << std::endl;

    return normalMapTexture;
}

std::vector<TerrainTriangle*> TerrainMeshGenerator::generateTerrainTriangles(
    std::vector<glm::vec3>& vertices) {
    // Grid of [2 * numRows][numCols] where each pair of rows corresponds to the two triangles per
    // quad row
    std::vector<std::vector<TerrainTriangle*>> triangleGrid(
        (triangleCount) * 2, std::vector<TerrainTriangle*>(triangleCount));

    std::vector<TerrainTriangle*> triangles;

    // triangleGrid contains 2 rows per single row of triangles. Each pair represents a single quad
    // from triangles.

    const float DEGENERATE_AREA_EPS = 0.00005f;  // tune based on your terrain scale

    int rowWidth = triangleCount + 1;

    for (int z = 0; z < triangleCount - 1; z++) {
        for (int x = 0; x < triangleCount - 1; x++) {
            // First triangle of the quad

            int topLeft = z * rowWidth + x;
            int topRight = z * rowWidth + (x + 1);
            int bottomLeft = (z + 1) * rowWidth + x;
            int bottomRight = (z + 1) * rowWidth + (x + 1);

            TerrainTriangle* triangle1 =
                new TerrainTriangle(vertices[topLeft], vertices[topRight], vertices[bottomLeft],
                                    topLeft, topRight, bottomLeft);

            glm::vec3 v1 = triangle1->vertices[0];
            glm::vec3 v2 = triangle1->vertices[1];
            glm::vec3 v3 = triangle1->vertices[2];
            glm::vec3 edge1 = v2 - v1;
            glm::vec3 edge2 = v3 - v1;
            float area = 0.5f * glm::length(glm::cross(edge1, edge2));
            if (area < DEGENERATE_AREA_EPS) {
                triangleGrid[z * 2][x] = nullptr;

            } else {
                triangles.push_back(triangle1);
                triangleGrid[z * 2][x] = triangle1;
            }

            // Second triangle of the quad

            TerrainTriangle* triangle2 =
                new TerrainTriangle(vertices[bottomLeft], vertices[topRight], vertices[bottomRight],
                                    bottomLeft, topRight, bottomRight);

            v1 = triangle2->vertices[0];
            v2 = triangle2->vertices[1];
            v3 = triangle2->vertices[2];
            edge1 = v2 - v1;
            edge2 = v3 - v1;
            area = 0.5f * glm::length(glm::cross(edge1, edge2));
            if (area < DEGENERATE_AREA_EPS) {
                triangleGrid[z * 2 + 1][x] = nullptr;

            } else {
                triangles.push_back(triangle2);
                triangleGrid[z * 2 + 1][x] = triangle2;
            }
        }
    }

    // Second pass: Establish connections
    for (int z = 0; z < (triangleCount - 1) * 2; z++) {
        for (int x = 0; x < triangleCount - 1; x++) {
            TerrainTriangle* currentTriangle = triangleGrid[z][x];

            if (currentTriangle == nullptr) continue;  // degenerate

            // Connect to the triangle sharing the hypotenuse (always exists)
            currentTriangle->adjacentTriangles[0] =
                triangleGrid[z ^ 1][x];  // XOR adds 1 if even, subtracts 1 if odd.
            if (currentTriangle->adjacentTriangles[0]) {
            }
            // Connect to the triangle on the right (if it exists)
            if (x < triangleCount - 2) {
                currentTriangle->adjacentTriangles[1] = triangleGrid[z][x + 1];
                // std::cout << "triangle sharing right side: " <<
                // currentTriangle->adjacentTriangles[1]->index << std::endl;
            }

            int zAdjacent = (z % 2 == 0) ? z + 2 : z - 2;

            // Connect to the triangle above/below (if it exists)
            if (zAdjacent >= 0 && zAdjacent < (triangleCount - 1) * 2) {
                currentTriangle->adjacentTriangles[2] = triangleGrid[zAdjacent][x];
            } else {
                currentTriangle->adjacentTriangles[2] = nullptr;
            }
        }
    }

    // Clean up the temporary grid
    triangleGrid.clear();
    return triangles;
}

std::vector<glm::vec3> TerrainMeshGenerator::generateVertices(
    const std::vector<std::vector<float>>& heightMap, int minX, int maxX, int minZ, int maxZ) {
    std::vector<glm::vec3> vertices;

    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {
            float t_x = static_cast<float>(x) / triangleCount;
            float t_z = static_cast<float>(z) / triangleCount;
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            float posY = this->heightMapGenerator->heightMapAt(heightMap, posX, posZ, minX, minZ);

            glm::vec3 vertex = glm::vec3(posX, posY, posZ);
            vertices.emplace_back(vertex);
        }
    }

    return vertices;
}

std::vector<unsigned int> TerrainMeshGenerator::generateStripIndices() {
    std::vector<unsigned int> stripIndices;

    int rowVertices = triangleCount + 1;

    for (int z = 0; z < triangleCount; ++z) {
        // Add the row strip
        for (int x = 0; x <= triangleCount; ++x) {
            stripIndices.push_back((z + 0) * rowVertices + x);  // top row
            stripIndices.push_back((z + 1) * rowVertices + x);  // bottom row
        }

        // Add two degenerate triangles (if not the last row)
        if (z < triangleCount - 1) {
            stripIndices.push_back((z + 1) * rowVertices +
                                   triangleCount);  // repeat last vertex of current strip
            stripIndices.push_back((z + 1) * rowVertices + 0);  // first vertex of next strip
        }
    }

    return std::move(stripIndices);
}

std::vector<unsigned int> TerrainMeshGenerator::generateQuadIndices() {
    std::vector<unsigned int> quadIndices;

    for (int z = 0; z < triangleCount; z++) {
        for (int x = 0; x < triangleCount; x++) {
            unsigned int topLeft = z * (triangleCount + 1) + x;
            unsigned int topRight = topLeft + 1;
            unsigned int bottomLeft = (z + 1) * (triangleCount + 1) + x;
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

    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {
            float u = (float)x / (float)triangleCount;  // 0.0 to 1.0
            float v = (float)z / (float)triangleCount;  // 0.0 to 1.0
            uvCoordinates.push_back(glm::vec2(u, v));
        }
    }

    return uvCoordinates;
}

std::vector<glm::vec3> TerrainMeshGenerator::calculateTangents(
    const std::vector<unsigned int>& quadIndices, const std::vector<glm::vec3>& vertices,
    const std::vector<glm::vec2>& uvCoordinates) {
    std::vector<glm::vec3> tangents(vertices.size(), glm::vec3(0.0f));
    std::vector<int> vertexContributions(vertices.size(), 0);

    for (size_t i = 0; i < quadIndices.size(); i += 3) {
        unsigned int i0 = quadIndices[i];
        unsigned int i1 = quadIndices[i + 1];
        unsigned int i2 = quadIndices[i + 2];

        if (i0 >= vertices.size() || i1 >= vertices.size() || i2 >= vertices.size()) {
            std::cerr << "Index out of bounds for vertices: " << i0 << ", " << i1 << ", " << i2
                      << std::endl;
            continue;
        }

        if (i0 >= uvCoordinates.size() || i1 >= uvCoordinates.size() ||
            i2 >= uvCoordinates.size()) {
            std::cerr << "Index out of bounds for uvCoordinates: " << i0 << ", " << i1 << ", " << i2
                      << std::endl;
            continue;
        }

        glm::vec3 p0 = vertices[i0], p1 = vertices[i1], p2 = vertices[i2];
        glm::vec2 uv0 = uvCoordinates[i0], uv1 = uvCoordinates[i1], uv2 = uvCoordinates[i2];

        glm::vec3 edge1 = p1 - p0, edge2 = p2 - p0;
        glm::vec2 deltaUV1 = uv1 - uv0, deltaUV2 = uv2 - uv0;

        float det = deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y;
        float epsilon = 1e-6f;
        float f = (det < 0.0f ? -1.0f : 1.0f) / fmaxf(fabsf(det), epsilon);

        glm::vec3 tangent(f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x),
                          f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y),
                          f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z));

        for (int j = 0; j < 3; ++j) {
            unsigned int idx = quadIndices[i + j];
            tangents[idx] += tangent;
            vertexContributions[idx]++;
        }
    }

    for (size_t i = 0; i < vertices.size(); ++i) {
        if (vertexContributions[i] > 0) {
            tangents[i] /= static_cast<float>(vertexContributions[i]);
            tangents[i] = glm::normalize(tangents[i]);
        }
    }

    return tangents;
}

std::vector<glm::vec3> TerrainMeshGenerator::calculateBitangents(
    std::vector<glm::vec3>& tangents, const std::vector<glm::vec3>& vertices,
    const std::vector<unsigned int>& quadIndices, const std::vector<glm::vec2>& uvCoordinates,
    std::vector<glm::vec3> normals) {
    std::vector<glm::vec3> bitangents(vertices.size(), glm::vec3(0.0f));
    std::vector<int> vertexContributions(vertices.size(), 0);

    for (size_t i = 0; i < quadIndices.size(); i += 3) {
        unsigned int i0 = quadIndices[i];
        unsigned int i1 = quadIndices[i + 1];
        unsigned int i2 = quadIndices[i + 2];

        glm::vec3 p0 = vertices[i0], p1 = vertices[i1], p2 = vertices[i2];
        glm::vec2 uv0 = uvCoordinates[i0], uv1 = uvCoordinates[i1], uv2 = uvCoordinates[i2];

        glm::vec3 edge1 = p1 - p0, edge2 = p2 - p0;
        glm::vec2 deltaUV1 = uv1 - uv0, deltaUV2 = uv2 - uv0;

        // Prevent fucky UVs (like in corners with tiny deltas) from blowing up the TBN
        float det = deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y;
        float epsilon = 1e-6f;
        float f = (det < 0.0f ? -1.0f : 1.0f) / fmaxf(fabsf(det), epsilon);
        glm::vec3 bitangent(f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x),
                            f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y),
                            f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z));

        for (int j = 0; j < 3; ++j) {
            unsigned int idx = quadIndices[i + j];
            bitangents[idx] += bitangent;
            vertexContributions[idx]++;
        }
    }

    for (size_t i = 0; i < vertices.size(); ++i) {
        if (vertexContributions[i] > 0) {
            bitangents[i] /= static_cast<float>(vertexContributions[i]);
            bitangents[i] = glm::normalize(bitangents[i]);
        }

        // Assume you have the original vertex normal
        glm::vec3 vertexNormal = normals[i];

        // Orthogonalize tangent against normal (Gram-Schmidt)
        tangents[i] =
            glm::normalize(tangents[i] - glm::dot(tangents[i], vertexNormal) * vertexNormal);

        // Calculate bitangent from normal and tangent
        glm::vec3 calculatedBitangent = glm::cross(vertexNormal, tangents[i]);

        // Check handedness - compare calculated bitangent with your computed one
        float handedness = (glm::dot(calculatedBitangent, bitangents[i]) < 0.0f) ? -1.0f : 1.0f;

        // Store handedness for shader use, or apply it directly
        bitangents[i] = calculatedBitangent * handedness;
    }

    return bitangents;
}

std::vector<glm::vec3> TerrainMeshGenerator::calculateSmoothNormals(
    const std::vector<TerrainTriangle*>& triangles) {
    int dimensions = (triangleCount + 1) * (triangleCount + 1);
    std::vector<int> contributionCount(dimensions);
    std::vector<glm::vec3> smoothNormals(dimensions, glm::vec3(0.0f));

    for (const auto& triangle : triangles) {
        for (int i = 0; i < 3; i++) {
            unsigned int index = triangle->indices[i];
            glm::vec3 normal = triangle->normal;
            smoothNormals[index] += normal;
            contributionCount[index]++;
        }
    }

    for (int i = 0; i < smoothNormals.size(); i++) {
        if (contributionCount[i] > 0) {
            smoothNormals[i] = glm::normalize(smoothNormals[i]);
        }
    }
    return smoothNormals;
}

bool TerrainMeshGenerator::triangleContainsVertex(TerrainTriangle* searchTriangle,
                                                  unsigned int index) {
    for (const auto searchVertex : searchTriangle->indices) {
        if (searchVertex == index) {
            return true;
        }
    }
    return false;
}

// Assumes normals, tangents, and bitangents are all the same size and valid
// tangents and bitangents are computed raw (possibly averaged) before calling this
void TerrainMeshGenerator::OrthogonalizeAndNormalizeTBN(const std::vector<glm::vec3>& normals,
                                                        std::vector<glm::vec3>& tangents,
                                                        std::vector<glm::vec3>& bitangents) {
    size_t count = normals.size();

    for (size_t i = 0; i < count; ++i) {
        const glm::vec3& N = normals[i];
        glm::vec3& T = tangents[i];
        glm::vec3& B = bitangents[i];

        // 1. Orthogonalize tangent against normal
        T = glm::normalize(T - N * glm::dot(N, T));

        // 2. Calculate bitangent from normal and tangent
        glm::vec3 calculatedBitangent = glm::cross(N, T);

        // 3. Determine handedness
        float handedness = (glm::dot(calculatedBitangent, B) < 0.0f) ? -1.0f : 1.0f;

        // 4. Apply handedness to bitangent
        B = calculatedBitangent * handedness;

        // Store handedness if you want to pack it (e.g., in tangent.w)
    }
}