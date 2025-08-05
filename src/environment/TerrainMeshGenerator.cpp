#define ENABLE_LOGGING

#include "TerrainMeshGenerator.hpp"

#include "GlobalVertexPool.hpp"
#include "common/log.hpp"
#include "core/Core.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/Terrain.hpp"
#include "environment/TerrainTriangle.hpp"
#include "rendering/AssetFilePath.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Model.hpp"
#include "rendering/Texture.hpp"
#include "rendering/TextureManager.hpp"

void TerrainMeshGenerator::generateSeed() {
    this->currentSeed = static_cast<uint32_t>(std::time(nullptr));
}

TerrainMeshGenerator::TerrainMeshGenerator(GlobalVertexPool& vertexPool, int triangleCount,
                                           bool useTriangleStrips)
    : vertexPool(vertexPool), triangleCount(triangleCount), useTriangleStrips(useTriangleStrips) {
    generateSeed();
    heightMapGenerator = new HeightMapGenerator(currentSeed);
}

void TerrainMeshGenerator::generateMeshData(TerrainMeshData& meshData, int minX, int minZ, int maxX,
                                            int maxZ) {
    generateVertices(meshData, minX, maxX, minZ, maxZ);

    generateQuadIndices(meshData, minX, minZ);

    generateTerrainTriangles(meshData, minX, maxX, minZ, maxZ);

    generateNormalizedUVs(meshData);

    generateSmoothNormals(meshData);

    generateTangents(meshData);
    generateBitangents(meshData);

    generateNormalMap(meshData, minX, minZ, maxX, maxZ);

    GLuint normalMapTextureValue =
        generateNormalMapTexture(meshData.normalMap, minX, minZ, maxX, maxZ);

    GLuint biomeMapTexture = this->heightMapGenerator->biomeMapGenerator.getBiomeTexture();
    Texture* biomeTexture = new Texture2D(biomeMapTexture, "biomeTexture", "2D", "");
    Textures.addTexture("biomeMapTexture", biomeTexture);

    Texture* geometryNormalMap =
        new Texture2D(normalMapTextureValue, "geometryNormalMap", "2D", "");
    Texture* detailNormalDirt = Textures.getTextureAs("normal_dirt", "detailNormalDirt");
    Texture* detailNormalGrass = Textures.getTextureAs("normal_grass", "detailNormalGrass");

    meshData.textures = {geometryNormalMap, biomeTexture, detailNormalDirt, detailNormalGrass};
}

Model* TerrainMeshGenerator::createModelFromMeshData(const TerrainMeshData& meshData) {
    std::vector<MeshVertex>& globalVertices = vertexPool.getGlobalVertices();
    const std::vector<unsigned int>& globalIndices = meshData.globalIndices;

    std::cout << "vertices: " << globalVertices.size() << " indices " << globalIndices.size()
              << std::endl;

    Model* terrainModel = new Model(globalVertices, globalIndices, meshData.textures);

    terrainModel->useTriangleStrips(useTriangleStrips);

    return terrainModel;
}

void TerrainMeshGenerator::generateNormalMap(TerrainMeshData& data, int minX, int minZ, int maxX,
                                             int maxZ) {
    int chunkWidth = maxX - minX;
    int chunkHeight = maxZ - minZ;

    data.normalMap.resize((worldMaxX - worldMinX + 1) * (worldMaxZ - worldMinZ + 1));
    float yScale = 1000.0f;

    for (int x = minX; x < maxX - 1; x++) {
        for (int z = minZ; z < maxZ - 1; z++) {
            int worldX = x;
            int worldZ = z;

            // sample neighbors properly
            float left = this->heightMapGenerator->getHeightAt(worldX - 1, worldZ);
            float right = this->heightMapGenerator->getHeightAt(worldX + 1, worldZ);
            float down = this->heightMapGenerator->getHeightAt(worldX, worldZ - 1);
            float up = this->heightMapGenerator->getHeightAt(worldX, worldZ + 1);

            glm::vec3 normal = glm::normalize(glm::vec3(right - left, yScale, up - down));
            normal = normal * 0.5f + glm::vec3(0.5f);  // remap to [0,1]

            data.normalMap[x + z * chunkWidth] = normal;
        }
    }
}

GLuint TerrainMeshGenerator::generateNormalMapTexture(const std::vector<glm::vec3>& normalMap,
                                                      int minX, int minZ, int maxX, int maxZ) {
    GLuint normalMapTexture;
    int chunkWidth = maxX - minX;
    int chunkHeight = maxZ - minZ;

    glGenTextures(1, &normalMapTexture);
    glBindTexture(GL_TEXTURE_2D, normalMapTexture);

    std::vector<unsigned char> normalMapBytes;
    normalMapBytes.reserve(normalMap.size() * 3);

    for (const auto& n : normalMap) {
        normalMapBytes.push_back(static_cast<unsigned char>(glm::clamp(n.r, 0.0f, 1.0f) * 255.0f));
        normalMapBytes.push_back(static_cast<unsigned char>(glm::clamp(n.g, 0.0f, 1.0f) * 255.0f));
        normalMapBytes.push_back(static_cast<unsigned char>(glm::clamp(n.b, 0.0f, 1.0f) * 255.0f));
    }

    // std::cout << "normalMap.size() * 3: " << normalMap.size() * 3 << std::endl;
    // std::cout << "normalMapBytes.size(): " << normalMapBytes.size() << std::endl;
    // std::cout << "chunkWidth * chunkHeight: " << chunkWidth * chunkHeight << std::endl;

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, chunkWidth, chunkHeight, 0, GL_RGB, GL_UNSIGNED_BYTE,
                 normalMapBytes.data());

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glGenerateMipmap(GL_TEXTURE_2D);

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cerr << "GL Error after normal map creation: " << err << std::endl;
    }
    return normalMapTexture;
}

void TerrainMeshGenerator::generateTerrainTriangles(TerrainMeshData& data, int minX, int minZ,
                                                    int maxX, int maxZ) {
    const float DEGENERATE_AREA_EPS = 0.00005f;  // tune based on your terrain scale

    std::vector<std::vector<TerrainTriangle*>> triangleGrid(
        triangleCount * 2, std::vector<TerrainTriangle*>(triangleCount, nullptr));

    data.triangles.reserve(data.triangles.size() + pow(triangleCount + 1, 2));

    auto vertices = vertexPool.getGlobalVertices();

    auto getPosition = [&](int idx) -> glm::vec3 {
        return vertices[idx].position;  // adjust if your MeshVertex uses a different field name
    };

    // Calculate this chunk's position in the world grid
    float chunkWidth = (maxX - minX);
    float chunkHeight = (maxZ - minZ);
    float worldWidth = (worldMaxX - worldMinX);
    float worldHeight = (worldMaxZ - worldMinZ);

    // Find which chunk this is (0, 1, 2, etc.) in each dimension
    int chunkX = (int)round((minX - worldMinX) / chunkWidth);
    int chunkZ = (int)round((minZ - worldMinZ) / chunkHeight);

    // Calculate the vertex offset for this chunk
    int offsetX = chunkX * triangleCount;
    int offsetZ = chunkZ * triangleCount;

    // Total row width across ALL chunks
    int totalRowWidth = ((int)round(worldWidth / chunkWidth) * triangleCount) + 1;

    for (int z = 0; z < triangleCount; z++) {
        for (int x = 0; x < triangleCount; x++) {
            // Add the offset to get global grid coordinates
            int idx0 = (offsetZ + z) * totalRowWidth + (offsetX + x);
            int idx1 = (offsetZ + z) * totalRowWidth + (offsetX + x + 1);
            int idx2 = (offsetZ + z + 1) * totalRowWidth + (offsetX + x);

            TerrainTriangle* triangle1 = new TerrainTriangle(getPosition(idx0), getPosition(idx1),
                                                             getPosition(idx2), idx0, idx1, idx2);

            glm::vec3 v1 = triangle1->vertices[0];
            glm::vec3 v2 = triangle1->vertices[1];
            glm::vec3 v3 = triangle1->vertices[2];
            glm::vec3 edge1 = v2 - v1;
            glm::vec3 edge2 = v3 - v1;
            float area = 0.5f * glm::length(glm::cross(edge1, edge2));
            if (area < DEGENERATE_AREA_EPS) {
                //     std::cout << "[Degenerate] triangle1 at grid (" << x << "," << z << ") "
                //               << "area=" << area << " verts: [" << glm::to_string(v1) << ", "
                //               << glm::to_string(v2) << ", " << glm::to_string(v3) << "]\n";
                triangleGrid[z * 2][x] = nullptr;
                delete triangle1;  // avoid leak
            } else {
                data.triangles.push_back(triangle1);
                triangleGrid[z * 2][x] = triangle1;
            }

            // Second triangle of the quad: (x+1,z), (x+1,z+1), (x,z+1)
            int idx3 = (offsetZ + z + 1) * totalRowWidth + (offsetX + x + 1);
            TerrainTriangle* triangle2 = new TerrainTriangle(getPosition(idx1), getPosition(idx3),
                                                             getPosition(idx2), idx1, idx3, idx2);

            v1 = triangle2->vertices[0];
            v2 = triangle2->vertices[1];
            v3 = triangle2->vertices[2];
            edge1 = v2 - v1;
            edge2 = v3 - v1;
            area = 0.5f * glm::length(glm::cross(edge1, edge2));
            if (area < DEGENERATE_AREA_EPS) {
                // std::cout << "[Degenerate] triangle2 at grid (" << x << "," << z << ") "
                //           << "area=" << area << " verts: [" << glm::to_string(v1) << ", "
                //           << glm::to_string(v2) << ", " << glm::to_string(v3) << "]\n";
                triangleGrid[z * 2 + 1][x] = nullptr;
                delete triangle2;
            } else {
                data.triangles.push_back(triangle2);
                triangleGrid[z * 2 + 1][x] = triangle2;
            }
        }
    }

    // Second pass: Establish adjacency
    int gridRows = (triangleCount - 1) * 2;
    int gridCols = triangleCount - 1;
    for (int z = 0; z < gridRows; z++) {
        for (int x = 0; x < gridCols; x++) {
            TerrainTriangle* current = triangleGrid[z][x];
            if (!current) continue;

            // hypotenuse neighbor (XOR flips between the paired triangle)
            current->adjacentTriangles[0] = triangleGrid[z ^ 1][x];

            // right neighbor
            if (x < gridCols - 1) {
                current->adjacentTriangles[1] = triangleGrid[z][x + 1];
            }

            // above/below in the quad grid
            int zAdjacent = (z % 2 == 0) ? z + 2 : z - 2;
            if (zAdjacent >= 0 && zAdjacent < gridRows) {
                current->adjacentTriangles[2] = triangleGrid[zAdjacent][x];
            } else {
                current->adjacentTriangles[2] = nullptr;
            }
        }
    }

    // cleanup temp grid (will free on destruction)
    triangleGrid.clear();
}

void TerrainMeshGenerator::generateVertices(TerrainMeshData& data, int minX, int maxX, int minZ,
                                            int maxZ) {
    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {
            int worldX = minX + x;
            int worldZ = minZ + z;

            float t_x = static_cast<float>(x) / triangleCount;
            float t_z = static_cast<float>(z) / triangleCount;
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            float posY = this->heightMapGenerator->getHeightAt(posX, posZ);

            glm::vec4 position = glm::vec4(posX, posY, posZ, 1.f);

            MeshVertex mv;
            mv.position = position;

            unsigned int globalIndex = vertexPool.addVertex(mv);

            vertexPool.addVertexRemap(worldX, worldZ, globalIndex);

            worldMinX = std::min(worldMinX, posX);
            worldMaxX = std::max(worldMaxX, posX);
            worldMinZ = std::min(worldMinZ, posZ);
            worldMaxZ = std::max(worldMaxZ, posZ);
        }
    }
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

void TerrainMeshGenerator::generateQuadIndices(TerrainMeshData& data, int minX, int minZ) {
    for (int z = 0; z < triangleCount; z++) {
        for (int x = 0; x < triangleCount; x++) {
            int worldX = minX + x;
            int worldZ = minZ + z;

            unsigned int topLeft = vertexPool.getVertexRemap(worldX, worldZ);
            unsigned int topRight = vertexPool.getVertexRemap(worldX + 1, worldZ);
            unsigned int bottomLeft = vertexPool.getVertexRemap(worldX, worldZ + 1);
            unsigned int bottomRight = vertexPool.getVertexRemap(worldX + 1, worldZ + 1);

            // First triangle
            data.globalIndices.push_back(topLeft);
            data.globalIndices.push_back(bottomLeft);
            data.globalIndices.push_back(topRight);

            // Second triangle
            data.globalIndices.push_back(topRight);
            data.globalIndices.push_back(bottomLeft);
            data.globalIndices.push_back(bottomRight);
        }
    }
}

void TerrainMeshGenerator::generateNormalizedUVs(TerrainMeshData& data) {
    auto vertices = vertexPool.getGlobalVertices();

    int height = worldMaxZ - worldMinZ;
    int depth = worldMaxX - worldMinX;

    float lowerX = std::min(worldMinX, worldMaxX);
    float upperX = std::max(worldMinX, worldMaxX);
    float spanX = upperX - lowerX;
    float invSpanX = (spanX > 0.f) ? 1.0f / spanX : 0.f;

    float lowerZ = std::min(worldMinZ, worldMaxZ);
    float upperZ = std::max(worldMinZ, worldMaxZ);
    float spanZ = upperZ - lowerZ;
    float invSpanZ = (spanZ > 0.f) ? 1.0f / spanZ : 0.f;

    for (auto& vertex : vertices) {
        float u = (vertex.position.x - worldMinX) * invSpanX;
        float v = (vertex.position.z - worldMinZ) * invSpanZ;
        vertex.texCoords = glm::vec2(u, v);
    }
}

void TerrainMeshGenerator::generateTangents(TerrainMeshData& data) {
    auto vertices = vertexPool.getGlobalVertices();

    std::vector<glm::vec3> accumTangent(vertices.size(), glm::vec3(0.0f));
    std::vector<int> contributionCount(vertices.size(), 0);

    size_t startIndex =
        data.triangles.size() == 0 ? 0 : data.triangles.size() - pow(triangleCount, 2);

    for (size_t i = startIndex; i < data.triangles.size(); i++) {
        auto& triangle = data.triangles[i];

        int index1 = triangle->indexA;
        int index2 = triangle->indexB;
        int index3 = triangle->indexC;

        unsigned int i0 = data.globalIndices[index1];
        unsigned int i1 = data.globalIndices[index2];
        unsigned int i2 = data.globalIndices[index3];

        MeshVertex v0 = vertices[i0];
        MeshVertex v1 = vertices[i1];
        MeshVertex v2 = vertices[i2];

        glm::vec3 p1 = glm::vec3(v1.position);
        glm::vec3 p2 = glm::vec3(v2.position);
        glm::vec3 p0 = glm::vec3(v0.position);

        glm::vec2 uv0 = v0.texCoords;
        glm::vec2 uv1 = v1.texCoords;
        glm::vec2 uv2 = v2.texCoords;

        glm::vec3 edge1 = p1 - p0;
        glm::vec3 edge2 = p2 - p0;
        glm::vec2 deltaUV1 = uv1 - uv0;
        glm::vec2 deltaUV2 = uv2 - uv0;

        float denom = deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y;
        if (fabs(denom) < 1e-6f) {
            // can't compute reliable tangent; skip this triangle
            continue;
        }
        float f = 1.0f / denom;

        glm::vec3 tangent = glm::vec3(f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x),
                                      f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y),
                                      f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z));

        accumTangent[i0] += tangent;
        accumTangent[i1] += tangent;
        accumTangent[i2] += tangent;
        contributionCount[i0]++;
        contributionCount[i1]++;
        contributionCount[i2]++;
    }

    // Average and normalize, write back into meshVertices
    for (size_t i = 0; i < vertices.size(); ++i) {
        if (contributionCount[i] > 0) {
            glm::vec3 avg = accumTangent[i] / static_cast<float>(contributionCount[i]);
            avg = glm::normalize(avg);
            vertices[i].tangent = avg;  // adjust field name if different
        } else {
            vertices[i].tangent = glm::vec3(0.0f);
        }
    }
}

void TerrainMeshGenerator::generateBitangents(TerrainMeshData& data) {
    auto vertices = vertexPool.getGlobalVertices();

    size_t vertCount = vertices.size();
    std::vector<glm::vec3> accumBitangent(vertCount, glm::vec3(0.0f));
    std::vector<int> contributionCount(vertCount, 0);

    const auto& indices = data.globalIndices;

    size_t startIndex =
        data.triangles.size() == 0 ? 0 : data.triangles.size() - pow(triangleCount, 2);

    for (size_t i = startIndex; i < data.triangles.size(); i++) {
        auto& triangle = data.triangles[i];

        int index1 = triangle->indexA;
        int index2 = triangle->indexB;
        int index3 = triangle->indexC;

        const MeshVertex& v0 = vertices[index1];
        const MeshVertex& v1 = vertices[index2];
        const MeshVertex& v2 = vertices[index3];

        glm::vec3 p0 = glm::vec3(v0.position);
        glm::vec3 p1 = glm::vec3(v1.position);
        glm::vec3 p2 = glm::vec3(v2.position);

        glm::vec2 uv0 = v0.texCoords;
        glm::vec2 uv1 = v1.texCoords;
        glm::vec2 uv2 = v2.texCoords;

        glm::vec3 edge1 = p1 - p0;
        glm::vec3 edge2 = p2 - p0;
        glm::vec2 deltaUV1 = uv1 - uv0;
        glm::vec2 deltaUV2 = uv2 - uv0;

        float denom = deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y;
        if (fabs(denom) < 1e-6f) {
            continue;  // unreliable, skip
        }
        float f = 1.0f / denom;

        glm::vec3 bitangent = glm::vec3(f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x),
                                        f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y),
                                        f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z));

        accumBitangent[index1] += bitangent;
        accumBitangent[index2] += bitangent;
        accumBitangent[index3] += bitangent;
        contributionCount[index1]++;
        contributionCount[index2]++;
        contributionCount[index3]++;
    }

    for (size_t i = 0; i < vertCount; ++i) {
        glm::vec3 bt = glm::vec3(0.0f);
        if (contributionCount[i] > 0) {
            bt = accumBitangent[i] / static_cast<float>(contributionCount[i]);
            bt = glm::normalize(bt);
        }

        // Optional: orthogonalize / fix handedness using stored tangent and normal
        glm::vec3 tangent = vertices[i].tangent;
        glm::vec3 normal = vertices[i].normal;  // assume you have this; adjust if different
        // Recompute a consistent bitangent: make it orthogonal to tangent
        bt = glm::normalize(bt - tangent * glm::dot(tangent, bt));

        // Determine handedness and flip if needed to match original orientation
        glm::vec3 computedNormal = glm::normalize(glm::cross(tangent, bt));
        if (glm::dot(computedNormal, normal) < 0.0f) {
            bt = -bt;
        }

        vertices[i].bitangent = bt;  // adjust field name if different
    }
}

void TerrainMeshGenerator::generateSmoothNormals(TerrainMeshData& data) {
    auto vertices = vertexPool.getGlobalVertices();

    size_t vertCount = static_cast<size_t>(triangleCount + 1) * (triangleCount + 1);

    std::unordered_map<int, int> contributionCount;   // index to accumulation count
    std::unordered_map<int, glm::vec3> accumNormals;  // index to average normal

    size_t startIndex =
        data.triangles.size() == 0 ? 0 : data.triangles.size() - pow(triangleCount, 2);

    for (size_t i = startIndex; i < data.triangles.size(); i++) {
        auto& triangle = data.triangles[i];
        glm::vec3 triNormal = triangle->normal;
        for (int i = 0; i < 3; ++i) {
            unsigned int idx = triangle->indices[i];
            accumNormals[idx] += triNormal;
            contributionCount[idx]++;
        }
    }

    for (size_t i = 0; i < vertCount; ++i) {
        glm::vec3 smooth = glm::vec3(0.0f);
        if (contributionCount[i] > 0) {
            smooth = glm::normalize(accumNormals[i]);
        }
        vertices[i].normal = smooth;  // adjust field name if different
    }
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