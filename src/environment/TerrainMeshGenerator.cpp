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

TerrainMeshGenerator::TerrainMeshGenerator(int triangleCount, bool useTriangleStrips) 
    : triangleCount(triangleCount), useTriangleStrips(useTriangleStrips) {}

Terrain* TerrainMeshGenerator::createTerrain(HeightMapGenerator* heightMapGenerator, int gridSize, int minX, int maxX, int minZ, int maxZ) {

    std::vector<glm::vec3> vertices = generateVertices(heightMapGenerator, minX, maxX, minZ, maxZ);
    std::vector<TerrainTriangle*> terrainTriangles = generateTerrainTriangles(vertices);

    Model* newModel = createModel(terrainTriangles, vertices);

    return new Terrain(newModel, terrainTriangles, gridSize, minX, maxX, minZ, maxZ, triangleCount);

}

std::vector<TerrainTriangle*> TerrainMeshGenerator::generateTerrainTriangles(std::vector<glm::vec3>& vertices) {

    std::vector<std::vector<TerrainTriangle*>> triangleGrid((triangleCount - 1) * 2, std::vector<TerrainTriangle*>(triangleCount - 1));

    std::vector<TerrainTriangle*> triangles;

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
            currentTriangle->adjacentTriangles[0] = triangleGrid[z ^ 1][x];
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



std::vector<glm::vec3> TerrainMeshGenerator::generateVertices(HeightMapGenerator* heightMapGenerator, int minX, int maxX, int minZ, int maxZ) {
    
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

    return vertices;
}

Model* TerrainMeshGenerator::createModel(std::vector<TerrainTriangle*>& terrainTriangles, std::vector<glm::vec3>& vertices) {

    std::vector<unsigned int> stripIndices = generateStripIndices();
    std::vector<unsigned int> quadIndices = generateQuadIndices();
    std::vector<glm::vec3> smoothNormals = calculateSmoothNormals(terrainTriangles);
    std::vector<glm::vec2> uvCoordinates = generateTerrainUV();
    std::vector<glm::vec3> tangents = calculateTangents(quadIndices, uvCoordinates, vertices);
    std::vector<glm::vec3> bitangents = calculateBitangents(tangents, vertices, quadIndices, uvCoordinates);

    std::vector<MeshVertex> meshVertices;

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
        //stripIndices, 
        Textures.getTexture("terrainTexture")
        );

      terrainModel->useTriangleStrips(true);
    } else {
        terrainModel = new Model(
            meshVertices, 
            quadIndices,
            Textures.getTexture("terrainTexture")
        );

        terrainModel->useTriangleStrips(false);
    }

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

std::vector<glm::vec2> TerrainMeshGenerator::generateTerrainUV() {
    std::vector<glm::vec2> uvCoordinates;
    int width = triangleCount + 1;
    int height = triangleCount + 1;

    uvCoordinates.resize(height * width);
    for (int z = 0; z < height; ++z) {
        for (int x = 0; x < width; ++x) {
            int index = z * width + x;
            glm::vec2 textureCoord = glm::vec2(
                static_cast<float>(x) / triangleCount,
                static_cast<float>(z) / triangleCount
            );
            uvCoordinates[index] = textureCoord;
        }
    }

    return uvCoordinates;
}

std::vector<glm::vec3> TerrainMeshGenerator::calculateTangents(std::vector<unsigned int>& quadIndices, const std::vector<glm::vec2>& uvCoordinates, std::vector<glm::vec3>& vertices) {
    std::vector<glm::vec3> tangents(vertices.size(), glm::vec3(0.0f));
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
    std::unordered_set<unsigned int> visitedVertices;
    std::vector<glm::vec3> smoothNormals;

    for (const auto& triangle : triangles) {
        for (int i = 0; i < 3; i++) {
            unsigned int index = triangle->indices[i];
            if (visitedVertices.find(index) == visitedVertices.end()) {
                glm::vec3 smoothNormal = calculateSmoothNormal(triangle, i);
                smoothNormals.push_back(smoothNormal);
                visitedVertices.insert(index);
            }
        }
    }

    return smoothNormals;
}


glm::vec3 TerrainMeshGenerator::calculateSmoothNormal(TerrainTriangle* triangle, unsigned int index) {

    glm::vec3 averageNormal(0.0f);
    std::unordered_set<TerrainTriangle*> visitedTriangles;

    calculateSmoothNormalRecursive(index, triangle, averageNormal, visitedTriangles);

    return glm::normalize(averageNormal);
}

void TerrainMeshGenerator::calculateSmoothNormalRecursive(unsigned int index, TerrainTriangle* triangle, 
                                    glm::vec3& averageNormal, 
                                    std::unordered_set<TerrainTriangle*>& visitedTriangles) {

    if (visitedTriangles.find(triangle) != visitedTriangles.end()) {
        return; // We've already visited this triangle
    }

    // Mark this triangle as visited
    visitedTriangles.insert(triangle);

    // Add this triangle's normal to the average
    averageNormal += triangle->normal;

    // Check adjacent triangles
    for (TerrainTriangle* adjacentTriangle : triangle->adjacentTriangles) {
        if (adjacentTriangle && triangleContainsVertex(adjacentTriangle, index)) {
            calculateSmoothNormalRecursive(index, adjacentTriangle, averageNormal, visitedTriangles);
        }
    }
}

bool TerrainMeshGenerator::triangleContainsVertex(TerrainTriangle* searchTriangle, unsigned int index) {
    for (const auto searchVertex : searchTriangle->indices) {
        if (searchVertex == index) {
            return true;
        }
    }
    return false;
}