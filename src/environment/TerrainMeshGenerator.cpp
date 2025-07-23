#include "TerrainMeshGenerator.hpp"
#include "environment/TerrainTriangle.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Texture.hpp"
#include "rendering/TextureManager.hpp"
#include "rendering/Model.hpp"
#include "rendering/AssetFilePath.hpp"
#include "rendering/Model.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/Terrain.hpp"
#include "rendering/TextureManager.hpp"

TerrainMeshGenerator::TerrainMeshGenerator(int triangleCount, bool useTriangleStrips) 
    : triangleCount(triangleCount), useTriangleStrips(useTriangleStrips) {}

Terrain* TerrainMeshGenerator::createTerrain(HeightMapGenerator* heightMapGenerator, int gridSize, int minX, int maxX, int minZ, int maxZ, int triangleCount) {
    std::cout << "Creating terrain mesh from (" << minX << ", " << minZ << ") to (" << maxX << ", " << maxZ << ")...\n";
    this->triangleCount = triangleCount;
    std::vector<glm::vec3> vertices = generateVertices(heightMapGenerator, minX, maxX, minZ, maxZ);
    std::vector<TerrainTriangle*> terrainTriangles = generateTerrainTriangles(vertices);

    Model* newModel = createModel(terrainTriangles, vertices, heightMapGenerator, minX, minZ, maxX, maxZ);

    std::cout << "Terrain mesh created with " << terrainTriangles.size() << " triangles.\n";

    chunkData.push_back({
        triangleCount,
        minX, maxX, minZ, maxZ
    });

    return new Terrain(newModel, terrainTriangles, gridSize, minX, maxX, minZ, maxZ, triangleCount);

}

std::vector<glm::vec3> TerrainMeshGenerator::generateNormalMap(HeightMapGenerator* heightMapGenerator,  int minX, int minZ, int maxX, int maxZ) {
    std::vector<glm::vec3> normalMap;
    std::cout << "Generating normal map...\n";

    int chunkWidth = maxX - minX;
    int chunkHeight = maxZ - minZ;

    normalMap.resize(chunkWidth * chunkHeight);

    float yScale = 1000.0f;

    // Histogram bins setup (10 bins from 0.0 to 1.0)
    const int bins = 10;
    std::vector<int> histR(bins, 0);
    std::vector<int> histG(bins, 0);
    std::vector<int> histB(bins, 0);

    // Compute normals, skip edges MAKE SURE IT'S ROW MAJOR
    for (int z = 1; z < chunkHeight - 1; z++) {
        for (int x = 1; x < chunkWidth - 1; x++) {
            int worldX = x + minX;
            int worldZ = z + minZ;

            float left = heightMapGenerator->heightMapAt(worldX - 1, worldZ);
            float right = heightMapGenerator->heightMapAt(worldX + 1, worldZ);
            float down = heightMapGenerator->heightMapAt(worldX, worldZ - 1);
            float up = heightMapGenerator->heightMapAt(worldX, worldZ + 1);

            // std::cout << "Height at (" << worldX << ", " << worldZ << "): "
            //           << "left: " << left << ", right: " << right
            //           << ", down: " << down << ", up: " << up << std::endl;

            glm::vec3 normal = glm::normalize(glm::vec3(right - left, yScale, up - down));
            
            // Remap from [-1,1] to [0,1]
            normal = normal * 0.5f + glm::vec3(0.5f);

            normalMap[x + z * chunkWidth] = normal;

            // Accumulate histogram counts per channel
            int binR = std::min(static_cast<int>(normal.x * bins), bins - 1);
            int binG = std::min(static_cast<int>(normal.y * bins), bins - 1);
            int binB = std::min(static_cast<int>(normal.z * bins), bins - 1);

            histR[binR]++;
            histG[binG]++;
            histB[binB]++;
        }
    }

    std::cout << "Normal map generated with size: " << normalMap.size() << "\n";

    // Output histogram frequencies
    std::cout << "\nNormal Map Component Histograms (bins = " << bins << "):\n";

    std::cout << "Red channel:\n";
    for (int i = 0; i < bins; i++) {
        float binStart = static_cast<float>(i) / bins;
        float binEnd = static_cast<float>(i + 1) / bins;
        std::cout << " [" << binStart << ", " << binEnd << "): " << histR[i] << "\n";
    }

    std::cout << "Green channel:\n";
    for (int i = 0; i < bins; i++) {
        float binStart = static_cast<float>(i) / bins;
        float binEnd = static_cast<float>(i + 1) / bins;
        std::cout << " [" << binStart << ", " << binEnd << "): " << histG[i] << "\n";
    }

    std::cout << "Blue channel:\n";
    for (int i = 0; i < bins; i++) {
        float binStart = static_cast<float>(i) / bins;
        float binEnd = static_cast<float>(i + 1) / bins;
        std::cout << " [" << binStart << ", " << binEnd << "): " << histB[i] << "\n";
    }

    return normalMap;
}

GLuint TerrainMeshGenerator::generateNormalMapTexture(std::vector<glm::vec3>& normalMap, int minX, int minZ, int maxX, int maxZ) {

    GLuint normalMapTexture;
    int chunkWidth = maxX - minX;
    int chunkHeight = maxZ - minZ;

    std::cout << "Generating normal map texture...\n";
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


    std::cout << "Normal map texture generated with ID: " << normalMapTexture << "\n";

    return normalMapTexture;
}


std::vector<TerrainTriangle*> TerrainMeshGenerator::generateTerrainTriangles(std::vector<glm::vec3>& vertices) {
    std::cout << "Generating terrain triangles...\n";
    std::vector<std::vector<TerrainTriangle*>> triangleGrid((triangleCount - 1) * 2, std::vector<TerrainTriangle*>(triangleCount - 1));

    std::vector<TerrainTriangle*> triangles;

    // triangleGrid contains 2 rows per single row of triangles. Each pair represents a single quad from triangles.

    for (int z = 0; z < triangleCount - 1; z++) {
        for (int x = 0; x < triangleCount - 1; x++) {
            // First triangle of the quad
            TerrainTriangle* triangle1 = new TerrainTriangle(
                vertices[z * triangleCount + x],
                vertices[z * triangleCount + (x + 1)],
                vertices[(z + 1) * triangleCount + x],
                z * triangleCount + x,
                z * triangleCount + (x + 1),
                (z + 1) * triangleCount + x
            );
            triangles.push_back(triangle1);
            triangleGrid[z * 2][x] = triangle1;

            // Second triangle of the quad
            TerrainTriangle* triangle2 = new TerrainTriangle(
                vertices[z * triangleCount + (x + 1)],
                vertices[(z + 1) * triangleCount + (x + 1)],
                vertices[(z + 1) * triangleCount + x],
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
    std::cout << "Generated " << triangles.size() << " terrain triangles.\n";
    return triangles;
}



std::vector<glm::vec3> TerrainMeshGenerator::generateVertices(HeightMapGenerator* heightMapGenerator, int minX, int maxX, int minZ, int maxZ) {
    std::cout << "Generating terrain vertices...\n";
    std::vector<glm::vec3> vertices;

    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {
            float t_x = static_cast<float>(x) / (triangleCount);
            float t_z = static_cast<float>(z) / (triangleCount);
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            float posY = heightMapGenerator->heightMapAt(posX, posZ);
            glm::vec3 vertex = glm::vec3(posX, posY, posZ);
            vertices.emplace_back(glm::vec3(posX, posY, posZ));

        }
    }

    std::cout << "Generated " << vertices.size() << " terrain vertices.\n";
    return vertices;
}

Model* TerrainMeshGenerator::createModel(std::vector<TerrainTriangle*>& terrainTriangles, std::vector<glm::vec3>& vertices, HeightMapGenerator* heightMapGenerator,
                                          int minX, int minZ, int maxX, int maxZ) {
    std::cout << "Creating Terrain model...\n";

    std::vector<unsigned int> stripIndices = generateStripIndices();
    std::vector<unsigned int> quadIndices = generateQuadIndices();
    std::vector<glm::vec3> smoothNormals = calculateSmoothNormals(terrainTriangles);
    std::vector<glm::vec2> uvCoordinates = generateGlobalUVs(vertices);
    std::vector<glm::vec3> tangents = calculateTangents(quadIndices, vertices, uvCoordinates);
    std::vector<glm::vec3> bitangents = calculateBitangents(tangents, vertices, quadIndices, uvCoordinates);

    GLuint biomeMapTexture = heightMapGenerator->biomeMapGenerator.getBiomeTexture();
    Texture* biomeTexture = new Texture2D(biomeMapTexture, "biomeTexture", "2D", "");
    Textures.addTexture("biomeMapTexture", biomeTexture);

    std::vector<glm::vec3> normalMapData = generateNormalMap(heightMapGenerator, minX, minZ, maxX, maxZ);
    GLuint normalMapTextureValue = generateNormalMapTexture(normalMapData, minX, minZ, maxX, maxZ);

    Texture* normalMapTexture = new Texture2D(normalMapTextureValue, "normalMapTexture", "2D", "");

    std::vector<MeshVertex> meshVertices;
    meshVertices.reserve(vertices.size() + 1);

    std::vector<Texture*> textures = { normalMapTexture, biomeTexture };

    std::cout << "Completed terrain mesh attibute generation." << std::endl;
    std::cout << "vertices:       " << vertices.size() << "\n";
    std::cout << "smoothNormals:  " << smoothNormals.size() << "\n";
    std::cout << "uvCoordinates:  " << uvCoordinates.size() << "\n";
    std::cout << "tangents:       " << tangents.size() << "\n";
    std::cout << "bitangents:     " << bitangents.size() << "\n";


    for (int i = 0; i < vertices.size(); i++) {
        meshVertices.emplace_back(
            glm::vec4(vertices[i], 1.0f),
            smoothNormals[i],
            uvCoordinates[i],
            tangents[i],
            bitangents[i]
        );
    }

    Model* terrainModel;
    
    if (useTriangleStrips) {
        terrainModel = new Model(
        meshVertices, 
        stripIndices,
        textures
        );

      terrainModel->useTriangleStrips(true);
    } else {
        terrainModel = new Model(
            meshVertices, 
            quadIndices,
            textures
        );

        terrainModel->useTriangleStrips(false);
    }
    std::cout << "Model created with " << meshVertices.size() << " vertices" << std::endl;

    return terrainModel;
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

    for (int z = 0; z < triangleCount - 1; z++) {
        for (int x = 0; x < triangleCount - 1; x++) {
            unsigned int topLeft = z * (triangleCount) + x;
            unsigned int topRight = topLeft + 1;
            unsigned int bottomLeft = (z + 1) * (triangleCount) + x;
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

std::vector<glm::vec2> TerrainMeshGenerator::generateGlobalUVs(std::vector<glm::vec3>& vertices) {

    std::vector<glm::vec2> uvCoordinates;
    uvCoordinates.reserve(vertices.size());

    std::cout << "worldMin: " << worldMin.x << ", " << worldMin.y << std::endl;
    std::cout << "worldMax: " << worldMax.x << ", " << worldMax.y << std::endl;

    float minU = std::numeric_limits<float>::max();
    float maxU = std::numeric_limits<float>::lowest();
    float minV = std::numeric_limits<float>::max();
    float maxV = std::numeric_limits<float>::lowest();

    for (const auto& vertex : vertices) {
        float u = (vertex.x - worldMin.x) / (worldMax.x - worldMin.x);
        float v = (vertex.z - worldMin.y) / (worldMax.y - worldMin.y);

        uvCoordinates.emplace_back(u, v);

        if (u < minU) minU = u;
        if (u > maxU) maxU = u;
        if (v < minV) minV = v;
        if (v > maxV) maxV = v;
    }

    std::cout << "UV ranges: U[" << minU << ", " << maxU << "], V[" << minV << ", " << maxV << "]" << std::endl;

    return uvCoordinates;
}


std::vector<glm::vec3> TerrainMeshGenerator::calculateTangents(
   const std::vector<unsigned int>& quadIndices, const std::vector<glm::vec3>& vertices, const  std::vector<glm::vec2>& uvCoordinates
) {
    std::vector<glm::vec3> tangents(vertices.size(), glm::vec3(0.0f));
    std::vector<int> vertexContributions(vertices.size(), 0);

    for (size_t i = 0; i < quadIndices.size(); i += 3) {
        unsigned int i0 = quadIndices[i];
        unsigned int i1 = quadIndices[i + 1];
        unsigned int i2 = quadIndices[i + 2];

    if (i0 >= vertices.size() || i1 >= vertices.size() || i2 >= vertices.size()) {
        std::cerr << "Index out of bounds for vertices: " << i0 << ", " << i1 << ", " << i2 << std::endl;
        continue;
    }

    if (i0 >= uvCoordinates.size() || i1 >= uvCoordinates.size() || i2 >= uvCoordinates.size()) {
        std::cerr << "Index out of bounds for uvCoordinates: " << i0 << ", " << i1 << ", " << i2 << std::endl;
        continue;
    }

        glm::vec3 p0 = vertices[i0], p1 = vertices[i1], p2 = vertices[i2];
        glm::vec2 uv0 = uvCoordinates[i0], uv1 = uvCoordinates[i1], uv2 = uvCoordinates[i2];
        // std::cout << "p0: " << p0.x << ", " << p0.y << ", " << p0.z << std::endl;
        // std::cout << "p1: " << p1.x << ", " << p1.y << ", " << p1.z << std::endl;
        // std::cout << "p2: " << p2.x << ", " << p2.y << ", " << p2.z << std::endl;
        // std::cout << "uv0: " << uv0.x << ", " << uv0.y << std::endl;
        // std::cout << "uv1: " << uv1.x << ", " << uv1.y << std::endl;
        // std::cout << "uv2: " << uv2.x << ", " << uv2.y << std::endl;


        glm::vec3 edge1 = p1 - p0, edge2 = p2 - p0;
        glm::vec2 deltaUV1 = uv1 - uv0, deltaUV2 = uv2 - uv0;

        // std::cout << "edge1: " << edge1.x << ", " << edge1.y << ", " << edge1.z << std::endl;
        // std::cout << "edge2: " << edge2.x << ", " << edge2.y << ", " << edge2.z << std::endl;
        // std::cout << "deltaUV1: " << deltaUV1.x << ", " << deltaUV1.y << std::endl;
        // std::cout << "deltaUV2: " << deltaUV2.x << ", " << deltaUV2.y << std::endl;


        float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);
        // std::cout <<  "denom (f): " << f << std::endl;

        glm::vec3 tangent(
            f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x),
            f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y),
            f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z)
        );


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
    const std::vector<glm::vec3>& tangents, std::vector<glm::vec3>& vertices, std::vector<unsigned int>& quadIndices, std::vector<glm::vec2>& uvCoordinates
) {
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

        float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);

        glm::vec3 bitangent(
            f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x),
            f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y),
            f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z)
        );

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

        // Optional: orthogonalize and flip for right-handed system
        glm::vec3 normal = glm::normalize(glm::cross(tangents[i], bitangents[i]));
        bitangents[i] = glm::normalize(bitangents[i]);
        if (glm::dot(glm::cross(normal, tangents[i]), bitangents[i]) < 0.0f) {
            bitangents[i] = -bitangents[i];
        }
    }

    return bitangents;
}

std::vector<glm::vec3> TerrainMeshGenerator::calculateSmoothNormals(std::vector<TerrainTriangle*>& triangles) {

    std::cout << "Calculating smoothed normals..." << std::endl;
    int dimensions = (triangleCount +1 ) * (triangleCount + 1);
    std::vector<int> contributionCount(dimensions);
    std::vector<glm::vec3> smoothNormals(dimensions, glm::vec3(0.0f) );

    for (const auto& triangle : triangles) {
        for (int i = 0; i < 3; i++) {
            unsigned int index = triangle->indices[i];
            glm::vec3 normal = triangle->normal;
            smoothNormals[index] += normal;
            contributionCount[index]++;

        }
    }

    std::cout << "Normalizing..." << std::endl;
    for (int i = 0; i < smoothNormals.size(); i++) {
        if (contributionCount[i] > 0) {
            smoothNormals[i] = glm::normalize(smoothNormals[i]);
        }
    }

    std::cout << "Completed calculating smoothed normals." << std::endl;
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