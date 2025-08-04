#define ENABLE_LOGGING

#include "TerrainMeshGenerator.hpp"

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

TerrainMeshGenerator::TerrainMeshGenerator(int triangleCount, bool useTriangleStrips)
    : triangleCount(triangleCount), useTriangleStrips(useTriangleStrips) {
    generateSeed();
    heightMapGenerator = new HeightMapGenerator(currentSeed);
}

TerrainMeshData TerrainMeshGenerator::generateMeshData(int gridSize, int minX, int minZ, int maxX,
                                                       int maxZ) {
    TerrainMeshData meshData;

    // populate height map early so other in-place funcs can use it
    meshData.heightMap = this->heightMapGenerator->generateHeightMap(gridSize, minX, minZ);

    // Generate base vertex grid and edge data
    generateVertices(meshData, minX, maxX, minZ, maxZ);

    // // Generate indices: either strip or quad IGNORED DUE TO USE OF CANONICAL VERTEX BUFFER
    // if (useTriangleStrips) {
    //     std::vector<unsigned int> stripIndices = generateStripIndices();
    //     meshData.indices = std::move(stripIndices);
    // } else {
    //     generateQuadIndices(meshData);  // in-place
    // }

    // Generate triangle connectivity (fills meshData.triangles)
    generateTerrainTriangles(meshData);

    // Generate UVs in-place
    generateNormalizedUVs(meshData);

    // Smooth normals from triangles into meshVertices.normal
    generateSmoothNormals(meshData);

    // Tangents & bitangents (writes into meshVertices.tangent / bitangent)
    generateTangents(meshData);
    generateBitangents(meshData);

    // Normal map (into meshData.normalMap) and texture creation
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

    return meshData;
}

Model* TerrainMeshGenerator::createModelFromMeshData(const TerrainMeshData& meshData) {
    Model* terrainModel =
        new Model(meshData.meshVertices, meshData.localIndices, meshData.textures);

    terrainModel->useTriangleStrips(useTriangleStrips);

    return terrainModel;
}

void TerrainMeshGenerator::generateNormalMap(TerrainMeshData& data, int minX, int minZ, int maxX,
                                             int maxZ) {
    int chunkWidth = maxX - minX;
    int chunkHeight = maxZ - minZ;

    data.normalMap.resize(chunkWidth * chunkHeight);
    float yScale = 1000.0f;

    for (int x = 1; x < chunkWidth - 1; x++) {
        for (int z = 1; z < chunkHeight - 1; z++) {
            int worldX = x + minX;
            int worldZ = z + minZ;

            // sample neighbors properly
            float left = this->heightMapGenerator->heightMapAt(data.heightMap, worldX - 1, worldZ,
                                                               minX, minZ);
            float right = this->heightMapGenerator->heightMapAt(data.heightMap, worldX + 1, worldZ,
                                                                minX, minZ);
            float down = this->heightMapGenerator->heightMapAt(data.heightMap, worldX, worldZ - 1,
                                                               minX, minZ);
            float up = this->heightMapGenerator->heightMapAt(data.heightMap, worldX, worldZ + 1,
                                                             minX, minZ);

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
void TerrainMeshGenerator::generateTerrainTriangles(TerrainMeshData& data) {
    const float DEGENERATE_AREA_EPS = 0.00005f;  // tune based on your terrain scale

    // Clear any existing triangles
    data.triangles.clear();

    // Temporary grid to help wire up adjacency: (triangleCount - 1) * 2 rows, each with
    // (triangleCount - 1) entries
    std::vector<std::vector<TerrainTriangle*>> triangleGrid(
        (triangleCount - 1) * 2, std::vector<TerrainTriangle*>(triangleCount - 1, nullptr));

    auto getPosition = [&](int idx) -> glm::vec3 {
        return data.meshVertices[idx]
            .position;  // adjust if your MeshVertex uses a different field name
    };

    for (int z = 0; z < triangleCount - 1; z++) {
        for (int x = 0; x < triangleCount - 1; x++) {
            int base = z * triangleCount;

            // First triangle of the quad: (x,z), (x+1,z), (x,z+1)
            int idx0 = base + x;
            int idx1 = base + (x + 1);
            int idx2 = (z + 1) * triangleCount + x;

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
            int idx3 = (z + 1) * triangleCount + (x + 1);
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
    // Reserve if you want (optional): total verts is (triangleCount+1)^2
    data.meshVertices.reserve((triangleCount + 1) * (triangleCount + 1));

    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {
            float t_x = static_cast<float>(x) / triangleCount;
            float t_z = static_cast<float>(z) / triangleCount;
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            float posY =
                this->heightMapGenerator->heightMapAt(data.heightMap, posX, posZ, minX, minZ);

            glm::vec4 position = glm::vec4(posX, posY, posZ, 1.f);

            MeshVertex mv;
            mv.position = position;

            unsigned int globalIndex = welder.addVertex(mv);

            auto [it, inserted] = data.globalToLocalIndex.try_emplace(
                globalIndex, static_cast<unsigned int>(data.localIndices.size()));

            if (inserted) {
                auto snapped = welder.getVertex(it->second);
                data.meshVertices.push_back(snapped);
            }

            data.localIndices.push_back(it->second);

            //     if (x == triangleCount) {  // Right edge
            //         data.rightEdgeIndices.push_back(index);
            //     }
            //     if (z == triangleCount) {  // Bottom edge
            //         data.bottomEdgeIndices.push_back(index);
            //     }

            //     if (z == 0) {  // Bottom edge
            //         data.topEdgeIndices.push_back(index);
            //     }

            //     if (x == 0) {  // Bottom edge
            //         data.leftEdgeIndices.push_back(index);
            //     }
            // }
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

void TerrainMeshGenerator::generateQuadIndices(TerrainMeshData& data) {
    data.localIndices.reserve(pow(triangleCount + 1, 2));

    for (int z = 0; z < triangleCount; z++) {
        for (int x = 0; x < triangleCount; x++) {
            int index = z * (triangleCount + 1) + x;

            unsigned int topLeft = z * (triangleCount + 1) + x;
            unsigned int topRight = topLeft + 1;
            unsigned int bottomLeft = (z + 1) * (triangleCount + 1) + x;
            unsigned int bottomRight = bottomLeft + 1;

            // First triangle
            data.localIndices.push_back(topLeft);
            data.localIndices.push_back(bottomLeft);
            data.localIndices.push_back(topRight);

            // Second triangle
            data.localIndices.push_back(topRight);
            data.localIndices.push_back(bottomLeft);
            data.localIndices.push_back(bottomRight);
        }
    }
}

void TerrainMeshGenerator::generateNormalizedUVs(TerrainMeshData& data) {
    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {
            int index = z * (triangleCount + 1) + x;

            float u = static_cast<float>(x) / static_cast<float>(triangleCount);
            float v = static_cast<float>(z) / static_cast<float>(triangleCount);
            int idx = z * (triangleCount + 1) + x;

            // Adjust if your MeshVertex has a different UV member name
            data.meshVertices[index].texCoords = glm::vec2(u, v);
        }
    }
}

void TerrainMeshGenerator::generateTangents(TerrainMeshData& data) {
    std::vector<glm::vec3> accumTangent(data.meshVertices.size(), glm::vec3(0.0f));
    std::vector<int> contributionCount(data.meshVertices.size(), 0);

    for (size_t i = 0; i + 2 < data.localIndices.size(); i += 3) {
        unsigned int i0 = data.localIndices[i];
        unsigned int i1 = data.localIndices[i + 1];
        unsigned int i2 = data.localIndices[i + 2];

        MeshVertex v0 = data.meshVertices[i0];
        MeshVertex v1 = data.meshVertices[i1];
        MeshVertex v2 = data.meshVertices[i2];

        glm::vec3 p1 = glm::vec3(v1.position);
        glm::vec3 p2 = glm::vec3(v2.position);
        glm::vec3 p0 = glm::vec3(v0.position);

        // std::cout << "v1 " << v1.position << std::endl;

        // glm::vec3 p0 = glm::vec3(v0.position);
        // glm::vec3 p1 = glm::vec3(v1.position);
        // glm::vec3 p2 = glm::vec3(v2.position);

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
    for (size_t i = 0; i < data.meshVertices.size(); ++i) {
        if (contributionCount[i] > 0) {
            glm::vec3 avg = accumTangent[i] / static_cast<float>(contributionCount[i]);
            avg = glm::normalize(avg);
            data.meshVertices[i].tangent = avg;  // adjust field name if different
        } else {
            data.meshVertices[i].tangent = glm::vec3(0.0f);
        }
    }
}

void TerrainMeshGenerator::generateBitangents(TerrainMeshData& data) {
    size_t vertCount = data.meshVertices.size();
    std::vector<glm::vec3> accumBitangent(vertCount, glm::vec3(0.0f));
    std::vector<int> contributionCount(vertCount, 0);

    const auto& indices = data.localIndices;

    for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        unsigned int i0 = indices[i];
        unsigned int i1 = indices[i + 1];
        unsigned int i2 = indices[i + 2];

        const MeshVertex& v0 = data.meshVertices[i0];
        const MeshVertex& v1 = data.meshVertices[i1];
        const MeshVertex& v2 = data.meshVertices[i2];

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

        accumBitangent[i0] += bitangent;
        accumBitangent[i1] += bitangent;
        accumBitangent[i2] += bitangent;
        contributionCount[i0]++;
        contributionCount[i1]++;
        contributionCount[i2]++;
    }

    for (size_t i = 0; i < vertCount; ++i) {
        glm::vec3 bt = glm::vec3(0.0f);
        if (contributionCount[i] > 0) {
            bt = accumBitangent[i] / static_cast<float>(contributionCount[i]);
            bt = glm::normalize(bt);
        }

        // Optional: orthogonalize / fix handedness using stored tangent and normal
        glm::vec3 tangent = data.meshVertices[i].tangent;
        glm::vec3 normal =
            data.meshVertices[i].normal;  // assume you have this; adjust if different
        // Recompute a consistent bitangent: make it orthogonal to tangent
        bt = glm::normalize(bt - tangent * glm::dot(tangent, bt));

        // Determine handedness and flip if needed to match original orientation
        glm::vec3 computedNormal = glm::normalize(glm::cross(tangent, bt));
        if (glm::dot(computedNormal, normal) < 0.0f) {
            bt = -bt;
        }

        data.meshVertices[i].bitangent = bt;  // adjust field name if different
    }
}

void TerrainMeshGenerator::generateSmoothNormals(TerrainMeshData& data) {
    size_t vertCount = static_cast<size_t>(triangleCount + 1) * (triangleCount + 1);

    std::vector<int> contributionCount(vertCount, 0);
    std::vector<glm::vec3> accumNormals(vertCount, glm::vec3(0.0f));

    for (const auto* triangle : data.triangles) {
        if (!triangle) continue;
        glm::vec3 triNormal = triangle->normal;
        for (int i = 0; i < 3; ++i) {
            unsigned int idx = triangle->indices[i];
            if (idx >= vertCount) continue;
            accumNormals[idx] += triNormal;
            contributionCount[idx]++;
        }
    }

    for (size_t i = 0; i < vertCount; ++i) {
        glm::vec3 smooth = glm::vec3(0.0f);
        if (contributionCount[i] > 0) {
            smooth = glm::normalize(accumNormals[i]);
        }
        data.meshVertices[i].normal = smooth;  // adjust field name if different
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