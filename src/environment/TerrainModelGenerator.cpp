#include "TerrainModelGenerator.hpp"
#include "collision/shapes/TerrainTriangle.hpp"
#include "core/Core.hpp"
#include "rendering/Texture.hpp"
#include "rendering/TextureManager.hpp"
#include "rendering/Model.hpp"
#include "rendering/AssetFilePath.hpp"

TerrainModelGenerator::TerrainModelGenerator(
    std::vector<TerrainTriangle*>& triangles, std::vector<glm::vec3>& vertices, int triangleCount
    ) : triangles(triangles), vertices(vertices), triangleCount(triangleCount) {
            generateTerrainUV();
            generateQuadIndices();
            terrainTextures = Textures.loadTexturesFromDirectory(AssetFilePath::terrainTextures);
}

std::vector<TerrainTriangle*> TerrainModelGenerator::generateModelAttributes() {
    
    calculateTangentsBitangents();
    calculateSmoothNormals();

    for (const auto& triangle : triangles) {
        for (int i = 0; i < 3; i++) {
            triangle->terrainVertices[i].tangent = tangents[triangle->terrainVertices[i].index];
            triangle->terrainVertices[i].bitangent = bitangents[triangle->terrainVertices[i].index];
            triangle->terrainVertices[i].textureUV = uvCoordinates[triangle->terrainVertices[i].index];
        }
    }
}

void TerrainModelGenerator::createModels() {
    generateModelAttributes();
    
    for (const auto& triangle : triangles) {
        Model* model = new Model();
        model->loadModel(triangle);
        triangle->triangleModel = model;
    }
}

std::vector<unsigned int> TerrainModelGenerator::generateQuadIndices() {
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
}


void TerrainModelGenerator::generateTerrainUV() {

    // generate the texCoords for each index.
    // assign the vertex
    int height = 10;
    int width = 10;

    uvCoordinates.resize(height * width);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int index = y * width + x;
            glm::vec2 textureCoord = glm::vec2(static_cast<float>(x) / (width - 1), static_cast<float>(y) / (height - 1));
            uvCoordinates[index] = textureCoord;
        }
    }
}

void TerrainModelGenerator::calculateTangentsBitangents() {
    
    // Initialize tangents and bitangents vectors
    tangents.resize(vertices.size(), glm::vec3(0.0f));
    bitangents.resize(vertices.size(), glm::vec3(0.0f));

    // Process each triangle
    for (size_t i = 0; i < quadIndices.size(); i += 3) {
        unsigned int i0 = quadIndices[i];
        unsigned int i1 = quadIndices[i + 1];
        unsigned int i2 = quadIndices[i + 2];

        glm::vec3 p0 = vertices[i0];
        glm::vec3 p1 = vertices[i1];
        glm::vec3 p2 = vertices[i2];

        glm::vec2 uv0 = uvCoordinates[i0];
        glm::vec2 uv1 = uvCoordinates[i1];
        glm::vec2 uv2 = uvCoordinates[i2];

        // Calculate edges
        glm::vec3 edge1 = p1 - p0;
        glm::vec3 edge2 = p2 - p0;

        // Calculate UV differences
        glm::vec2 deltaUV1 = uv1 - uv0;
        glm::vec2 deltaUV2 = uv2 - uv0;

        // Calculate tangent and bitangent
        float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);

        glm::vec3 tangent, bitangent;

        tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
        tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
        tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);

        bitangent.x = f * (-deltaUV2.x * edge1.x + deltaUV1.x * edge2.x);
        bitangent.y = f * (-deltaUV2.x * edge1.y + deltaUV1.x * edge2.y);
        bitangent.z = f * (-deltaUV2.x * edge1.z + deltaUV1.x * edge2.z);

        // Accumulate the tangents and bitangents for each vertex of the triangle
        tangents[i0] += tangent;
        tangents[i1] += tangent;
        tangents[i2] += tangent;

        bitangents[i0] += bitangent;
        bitangents[i1] += bitangent;
        bitangents[i2] += bitangent;
    }

    // Normalize and orthogonalize the tangents and bitangents
    for (size_t i = 0; i < vertices.size(); ++i) {
        glm::vec3 normal = glm::normalize(glm::cross(tangents[i], bitangents[i]));
        
        tangents[i] = glm::normalize(tangents[i] - normal * glm::dot(normal, tangents[i]));
        bitangents[i] = glm::normalize(bitangents[i]);

        // Ensure right-handed coordinate system
        if (glm::dot(glm::cross(normal, tangents[i]), bitangents[i]) < 0.0f) {
            tangents[i] = -tangents[i];
        }
    }
}

void TerrainModelGenerator::calculateSmoothNormals() {
    for (auto triangle : triangles) {
        for (int i = 0; i < 3; i++) {
            triangle->terrainVertices[i].smoothNormal = calculateSmoothNormal(triangle, i);
        }
    }
}

glm::vec3 TerrainModelGenerator::calculateSmoothNormal(TerrainTriangle* triangle, unsigned int index) {

    glm::vec3 averageNormal(0.0f);
    std::unordered_set<TerrainTriangle*> visitedTriangles;

    calculateSmoothNormalRecursive(index, triangle, averageNormal, visitedTriangles);

    return glm::normalize(averageNormal);
}

void TerrainModelGenerator::calculateSmoothNormalRecursive(unsigned int index, TerrainTriangle* triangle, 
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

bool TerrainModelGenerator::triangleContainsVertex(TerrainTriangle* searchTriangle, unsigned int index) {
    for (const auto searchVertex : searchTriangle->terrainVertices) {
        if (searchVertex.index == index) {
            return true;
        }
    }
    return false;
}