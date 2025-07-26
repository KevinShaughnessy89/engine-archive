#define ENABLE_LOGGING

#include "TerrainMeshGenerator.hpp"
#include "environment/TerrainTriangle.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Texture.hpp"
#include "rendering/TextureManager.hpp"
#include "rendering/AssetFilePath.hpp"
#include "rendering/Model.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/Terrain.hpp"
#include "rendering/TextureManager.hpp"
#include "common/log.hpp"


void TerrainMeshGenerator::generateSeed() {    
    this->currentSeed = static_cast<uint32_t>(std::time(nullptr));
}


TerrainMeshGenerator::TerrainMeshGenerator(int triangleCount, bool useTriangleStrips) 
    : triangleCount(triangleCount), useTriangleStrips(useTriangleStrips) {
        generateSeed();
        heightMapGenerator = new HeightMapGenerator(currentSeed);
    }

TerrainMeshData TerrainMeshGenerator::calculateMeshData(
    const std::vector<TerrainTriangle*>& terrainTriangles, 
    const std::vector<float>& vertices, 
    const std::vector<std::vector<float>>& heightMap,
    int minX, int minZ, int maxX, int maxZ) 
{
    TerrainMeshData meshData;

    std::vector<unsigned int> stripIndices = generateStripIndices();
    std::vector<unsigned int> quadIndices = generateQuadIndices();
    std::vector<float> smoothNormals = calculateSmoothNormals(terrainTriangles);
    std::vector<float> uvCoordinates = generateNormalizedUVs(vertices);
    std::vector<float> tangents = calculateTangents(quadIndices, vertices, uvCoordinates);
    std::vector<float> bitangents = calculateBitangents(tangents, vertices, quadIndices, uvCoordinates);

    GLuint biomeMapTexture = this->heightMapGenerator->biomeMapGenerator.getBiomeTexture();
    Texture* biomeTexture = new Texture2D(biomeMapTexture, "biomeTexture", "2D", "");
    Textures.addTexture("biomeMapTexture", biomeTexture);

    std::vector<glm::vec3> normalMapData = generateNormalMap(heightMap, minX, minZ, maxX, maxZ);
    meshData.normalMapData = normalMapData;
    std::cout << "creating geometry normal map" << std::endl;
    Texture* detailNormalDirt = Textures.getTextureAs("normal_dirt", "detailNormalDirt");
    Texture* detailNormalGrass = Textures.getTextureAs("normal_grass", "detailNormalGrass");

    meshData.textures = { biomeTexture, detailNormalDirt, detailNormalGrass };

    int vertexCount = vertices.size() / 4;
    meshData.positions.reserve(vertexCount * 4);  // 4 floats per position (x,y,z,w)
    meshData.normals.reserve(vertexCount * 3);    // 3 floats per normal
    meshData.texCoords.reserve(vertexCount * 2);  // 2 floats per texCoord
    meshData.tangents.reserve(vertexCount * 3);   // 3 floats per tangent
    meshData.bitangents.reserve(vertexCount * 3); // 3 floats per bitangent

    for (int i = 0; i < vertexCount; i++) {
        // Position (x, y, z, w)
        meshData.positions.push_back(vertices[i*3]);
        meshData.positions.push_back(vertices[i*3+1]);
        meshData.positions.push_back(vertices[i*3+2]);
        meshData.positions.push_back(1.0f);
        
        // Normal (x, y, z)
        meshData.normals.push_back(smoothNormals[i*3]);
        meshData.normals.push_back(smoothNormals[i*3+1]);
        meshData.normals.push_back(smoothNormals[i*3+2]);
        
        // Texture coordinates (u, v)
        meshData.texCoords.push_back(uvCoordinates[i*2]);
        meshData.texCoords.push_back(uvCoordinates[i*2+1]);
        
        // Tangent (x, y, z)
        meshData.tangents.push_back(tangents[i*3]);
        meshData.tangents.push_back(tangents[i*3+1]);
        meshData.tangents.push_back(tangents[i*3+2]);
        
        // Bitangent (x, y, z)
        meshData.bitangents.push_back(bitangents[i*3]);
        meshData.bitangents.push_back(bitangents[i*3+1]);
        meshData.bitangents.push_back(bitangents[i*3+2]);
    }

    meshData.indices = useTriangleStrips ? stripIndices : quadIndices;

    meshData.triangles = terrainTriangles;

    return meshData;
}

Model* TerrainMeshGenerator::createModelFromMeshData(
    TerrainMeshData meshData

) {

    Model* terrainModel = new Model(
        std::move(meshData.positions),
        std::move(meshData.indices),
        std::move(meshData.texCoords),
        std::move(meshData.normals),
        std::move(meshData.tangents),
        std::move(meshData.bitangents),
        meshData.textures
    );


    terrainModel->useTriangleStrips(useTriangleStrips);

    return terrainModel;
}

TerrainMeshData TerrainMeshGenerator::generateMeshData(int gridSize, int minX, int maxX, int minZ, int maxZ) {

    auto heightMap = this->heightMapGenerator->generateHeightMap(gridSize, minX, minZ);

    std::vector<float> vertices = generateVertices(heightMap, minX, maxX, minZ, maxZ);

    std::vector<TerrainTriangle*> terrainTriangles = generateTerrainTriangles(vertices);

    TerrainMeshData meshData = calculateMeshData(terrainTriangles, vertices, heightMap, minX, minZ, maxX, maxZ);

    chunkData.push_back({
        triangleCount,
        minX, maxX, minZ, maxZ
    });

    return meshData;
}


std::vector<glm::vec3> TerrainMeshGenerator::generateNormalMap(
    const std::vector<std::vector<float>>& heightMap, int minX, int minZ, int maxX, int maxZ
) {
    std::vector<glm::vec3> normalMap;

    int chunkWidth = maxX - minX;
    int chunkHeight = maxZ - minZ;

    normalMap.resize(chunkWidth * chunkHeight);

    float yScale = 1000.0f;

    for (int x = 1; x < chunkWidth - 1; x++) {
        for (int z = 1; z < chunkHeight - 1; z++) {
            int worldX = x + minX;
            int worldZ = z + minZ;

            float left = this->heightMapGenerator->heightMapAt(heightMap, worldX , worldZ, minX, minZ);
            float right = this->heightMapGenerator->heightMapAt(heightMap, worldX, worldZ, minX, minZ);
            float down = this->heightMapGenerator->heightMapAt(heightMap, worldX, worldZ, minX, minZ);
            float up = this->heightMapGenerator->heightMapAt(heightMap, worldX, worldZ, minX, minZ);

            glm::vec3 normal = glm::normalize(glm::vec3(right - left, yScale, up - down));
            normal = normal * 0.5f + glm::vec3(0.5f);

            normalMap[x + z * chunkWidth] = normal;
        }
    }

    return normalMap;
}



GLuint TerrainMeshGenerator::generateNormalMapTexture(const std::vector<glm::vec3>& normalMap, int minX, int minZ, int maxX, int maxZ) {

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

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, chunkWidth, chunkHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, normalMapBytes.data());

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



std::vector<TerrainTriangle*> TerrainMeshGenerator::generateTerrainTriangles(std::vector<float>& vertices) {
    std::vector<std::vector<TerrainTriangle*>> triangleGrid((triangleCount - 1) * 2, std::vector<TerrainTriangle*>(triangleCount - 1));

    std::vector<TerrainTriangle*> triangles;

    // triangleGrid contains 2 rows per single row of triangles. Each pair represents a single quad from triangles.

    for (int z = 0; z < triangleCount - 1; z++) {
        for (int x = 0; x < triangleCount - 1; x++) {
            // First triangle of the quad
            int idx1 = (z * triangleCount + x) * 3;
            int idx2 = (z * triangleCount + (x + 1)) * 3;
            int idx3 = ((z + 1) * triangleCount + x) * 3;
            
            TerrainTriangle* triangle1 = new TerrainTriangle(
                glm::vec3(vertices[idx1], vertices[idx1+1], vertices[idx1+2]),
                glm::vec3(vertices[idx2], vertices[idx2+1], vertices[idx2+2]),
                glm::vec3(vertices[idx3], vertices[idx3+1], vertices[idx3+2]),
                z * triangleCount + x,
                z * triangleCount + (x + 1),
                (z + 1) * triangleCount + x
            );
            triangles.push_back(triangle1);
            triangleGrid[z * 2][x] = triangle1;

            // Second triangle of the quad
            int idx4 = (z * triangleCount + (x + 1)) * 3;
            int idx5 = ((z + 1) * triangleCount + (x + 1)) * 3;
            int idx6 = ((z + 1) * triangleCount + x) * 3;
            
            TerrainTriangle* triangle2 = new TerrainTriangle(
                glm::vec3(vertices[idx4], vertices[idx4+1], vertices[idx4+2]),
                glm::vec3(vertices[idx5], vertices[idx5+1], vertices[idx5+2]),
                glm::vec3(vertices[idx6], vertices[idx6+1], vertices[idx6+2]),
                z * triangleCount + (x + 1),
                (z + 1) * triangleCount + (x + 1),
                (z + 1) * triangleCount + x
            );
            triangles.push_back(triangle2);
            triangleGrid[z * 2 + 1][x] = triangle2;
        }
    }

    // Second pass: Establish connections
    for (int z = 0; z < (triangleCount - 1) * 2; z++) {
        for (int x = 0; x < triangleCount - 1; x++) {
            
            TerrainTriangle* currentTriangle = triangleGrid[z][x];
            // Connect to the triangle sharing the hypotenuse (always exists)
            currentTriangle->adjacentTriangles[0] = triangleGrid[z ^ 1][x]; // XOR adds 1 if even, subtracts 1 if odd.
            if (currentTriangle->adjacentTriangles[0]) {

            }
            // Connect to the triangle on the right (if it exists)
            if (x < triangleCount - 2) {
                currentTriangle->adjacentTriangles[1] = triangleGrid[z][x + 1];
                // std::cout << "triangle sharing right side: " << currentTriangle->adjacentTriangles[1]->index << std::endl;
            }

            int zAdjacent = (z % 2 == 0) ? z + 2 : z - 2;
        
            // Connect to the triangle above/below (if it exists)
            if (zAdjacent >= 0 && zAdjacent < (triangleCount - 1) * 2) {
                currentTriangle->adjacentTriangles[2] = triangleGrid[zAdjacent][x];
            }
            else {
                currentTriangle->adjacentTriangles[2] = nullptr;
            }
        }
    }

    // Clean up the temporary grid
    triangleGrid.clear();
    return triangles;
}



std::vector<float> TerrainMeshGenerator::generateVertices(
   const std::vector<std::vector<float>>& heightMap, int minX, int maxX, int minZ, int maxZ
) {
    std::vector<float> vertices;
    vertices.reserve((triangleCount + 1) * (triangleCount + 1) * 4);

    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {

            float t_x = static_cast<float>(x) / triangleCount;
            float t_z = static_cast<float>(z) / triangleCount;
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            float posY = this->heightMapGenerator->heightMapAt(heightMap, posX, posZ, minX, minZ);

            vertices.push_back(posX);
            vertices.push_back(posY);
            vertices.push_back(posZ);
            vertices.push_back(1.0f); // w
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
            stripIndices.push_back((z + 0) * rowVertices + x); // top row
            stripIndices.push_back((z + 1) * rowVertices + x); // bottom row
        }

        // Add two degenerate triangles (if not the last row)
        if (z < triangleCount - 1) {
            stripIndices.push_back((z + 1) * rowVertices + triangleCount);     // repeat last vertex of current strip
            stripIndices.push_back((z + 1) * rowVertices + 0);                 // first vertex of next strip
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

std::vector<float> TerrainMeshGenerator::generateNormalizedUVs(const std::vector<float>& vertices) {
    std::vector<float> uvCoordinates;
    int vertexCount = vertices.size() / 3;
    uvCoordinates.reserve(vertexCount * 2);

    for (int x = 0; x <= triangleCount; x++) {
        for (int z = 0; z <= triangleCount; z++) {
            float u = (float)x / (float)triangleCount;  // 0.0 to 1.0
            float v = (float)z / (float)triangleCount;  // 0.0 to 1.0
            uvCoordinates.push_back(u);
            uvCoordinates.push_back(v);
        }
    }

    return uvCoordinates;
}

std::vector<float> TerrainMeshGenerator::calculateTangents(
   const std::vector<unsigned int>& quadIndices, const std::vector<float>& vertices, const std::vector<float>& uvCoordinates
) {
    int vertexCount = vertices.size() / 3;
    std::vector<float> tangents(vertexCount * 3, 0.0f);
    std::vector<int> vertexContributions(vertexCount, 0);

    for (size_t i = 0; i < quadIndices.size(); i += 3) {
        unsigned int i0 = quadIndices[i];
        unsigned int i1 = quadIndices[i + 1];
        unsigned int i2 = quadIndices[i + 2];

        if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount) {
            std::cerr << "Index out of bounds for vertices: " << i0 << ", " << i1 << ", " << i2 << std::endl;
            continue;
        }

        glm::vec3 p0(vertices[i0*3], vertices[i0*3+1], vertices[i0*3+2]);
        glm::vec3 p1(vertices[i1*3], vertices[i1*3+1], vertices[i1*3+2]);
        glm::vec3 p2(vertices[i2*3], vertices[i2*3+1], vertices[i2*3+2]);
        
        glm::vec2 uv0(uvCoordinates[i0*2], uvCoordinates[i0*2+1]);
        glm::vec2 uv1(uvCoordinates[i1*2], uvCoordinates[i1*2+1]);
        glm::vec2 uv2(uvCoordinates[i2*2], uvCoordinates[i2*2+1]);

        glm::vec3 edge1 = p1 - p0, edge2 = p2 - p0;
        glm::vec2 deltaUV1 = uv1 - uv0, deltaUV2 = uv2 - uv0;

        float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);

        glm::vec3 tangent(
            f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x),
            f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y),
            f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z)
        );

        for (int j = 0; j < 3; ++j) {
            unsigned int idx = quadIndices[i + j];
            tangents[idx*3] += tangent.x;
            tangents[idx*3+1] += tangent.y;
            tangents[idx*3+2] += tangent.z;
            vertexContributions[idx]++;
        }
    }

    for (int i = 0; i < vertexCount; ++i) {
        if (vertexContributions[i] > 0) {
            tangents[i*3] /= static_cast<float>(vertexContributions[i]);
            tangents[i*3+1] /= static_cast<float>(vertexContributions[i]);
            tangents[i*3+2] /= static_cast<float>(vertexContributions[i]);
            
            glm::vec3 tangent(tangents[i*3], tangents[i*3+1], tangents[i*3+2]);
            tangent = glm::normalize(tangent);
            tangents[i*3] = tangent.x;
            tangents[i*3+1] = tangent.y;
            tangents[i*3+2] = tangent.z;
        }
    }

    return tangents;
}


std::vector<float> TerrainMeshGenerator::calculateBitangents(
    const std::vector<float>& tangents, const std::vector<float>& vertices,
    const std::vector<unsigned int>& quadIndices, const std::vector<float>& uvCoordinates
) {
    int vertexCount = vertices.size() / 3;
    std::vector<float> bitangents(vertexCount * 3, 0.0f);
    std::vector<int> vertexContributions(vertexCount, 0);

    for (size_t i = 0; i < quadIndices.size(); i += 3) {
        unsigned int i0 = quadIndices[i];
        unsigned int i1 = quadIndices[i + 1];
        unsigned int i2 = quadIndices[i + 2];

        glm::vec3 p0(vertices[i0*3], vertices[i0*3+1], vertices[i0*3+2]);
        glm::vec3 p1(vertices[i1*3], vertices[i1*3+1], vertices[i1*3+2]);
        glm::vec3 p2(vertices[i2*3], vertices[i2*3+1], vertices[i2*3+2]);
        
        glm::vec2 uv0(uvCoordinates[i0*2], uvCoordinates[i0*2+1]);
        glm::vec2 uv1(uvCoordinates[i1*2], uvCoordinates[i1*2+1]);
        glm::vec2 uv2(uvCoordinates[i2*2], uvCoordinates[i2*2+1]);

        glm::vec3 edge1 = p1 - p0, edge2 = p2 - p0;
        glm::vec2 deltaUV1 = uv1 - uv0, deltaUV2 = uv2 - uv0;

        float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);

        glm::vec3 bitangent(
            f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x),
            f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y),
            f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z)
        );

        for (int j = 0; j < 3; ++j) {
            unsigned int idx = quadIndices[i + j];
            bitangents[idx*3] += bitangent.x;
            bitangents[idx*3+1] += bitangent.y;
            bitangents[idx*3+2] += bitangent.z;
            vertexContributions[idx]++;
        }
    }

    for (int i = 0; i < vertexCount; ++i) {
        if (vertexContributions[i] > 0) {
            bitangents[i*3] /= static_cast<float>(vertexContributions[i]);
            bitangents[i*3+1] /= static_cast<float>(vertexContributions[i]);
            bitangents[i*3+2] /= static_cast<float>(vertexContributions[i]);
            
            glm::vec3 bitangent(bitangents[i*3], bitangents[i*3+1], bitangents[i*3+2]);
            bitangent = glm::normalize(bitangent);

            // Optional: orthogonalize and flip for right-handed system
            glm::vec3 tangent(tangents[i*3], tangents[i*3+1], tangents[i*3+2]);
            glm::vec3 normal = glm::normalize(glm::cross(tangent, bitangent));
            bitangent = glm::normalize(bitangent);
            if (glm::dot(glm::cross(normal, tangent), bitangent) < 0.0f) {
                bitangent = -bitangent;
            }
            
            bitangents[i*3] = bitangent.x;
            bitangents[i*3+1] = bitangent.y;
            bitangents[i*3+2] = bitangent.z;
        }
    }

    return bitangents;
}

std::vector<float> TerrainMeshGenerator::calculateSmoothNormals(const std::vector<TerrainTriangle*>& triangles) {

    int vertexCount = (triangleCount + 1) * (triangleCount + 1);
    std::vector<int> contributionCount(vertexCount);
    std::vector<float> smoothNormals(vertexCount * 3, 0.0f);

    for (const auto& triangle : triangles) {
        for (int i = 0; i < 3; i++) {
            unsigned int index = triangle->indices[i];
            glm::vec3 normal = triangle->normal;
            smoothNormals[index*3] += normal.x;
            smoothNormals[index*3+1] += normal.y;
            smoothNormals[index*3+2] += normal.z;
            contributionCount[index]++;
        }
    }

    for (int i = 0; i < vertexCount; i++) {
        if (contributionCount[i] > 0) {
            smoothNormals[i*3] /= contributionCount[i];
            smoothNormals[i*3+1] /= contributionCount[i];
            smoothNormals[i*3+2] /= contributionCount[i];
            
            glm::vec3 normal(smoothNormals[i*3], smoothNormals[i*3+1], smoothNormals[i*3+2]);
            normal = glm::normalize(normal);
            smoothNormals[i*3] = normal.x;
            smoothNormals[i*3+1] = normal.y;
            smoothNormals[i*3+2] = normal.z;
        }
    }
    return smoothNormals;
}

bool TerrainMeshGenerator::triangleContainsVertex(TerrainTriangle* searchTriangle, unsigned int index) {
    for (const auto searchVertex : searchTriangle->indices) {
        if (searchVertex == index) {
            return true;
        }
    }
    return false;
}