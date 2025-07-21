#include "TerrainMeshGenerator.hpp"
#include "environment/TerrainTriangle.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Texture.hpp"
#include "rendering/TextureManager.hpp"
#include "rendering/Model.hpp"
#include "rendering/AssetFilePath.hpp"
#include "rendering/Model.hpp"

TerrainMeshGenerator::TerrainMeshGenerator(std::vector<TerrainTriangle*>& triangles, std::vector<glm::vec3>& vertices, int triangleCount, bool useTriangleStrips)
    : vertices(vertices), triangles(triangles), triangleCount(triangleCount) {
        createModel();
    }

void TerrainMeshGenerator::createModel(bool useTriangleStrips) {

    generateStripIndices();
    generateQuadIndices();
    generateTerrainUV();
    generateVertexAttributes();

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

    if (useTriangleStrips) {
        terrainModel = new Model(
        meshVertices, 
        this->stripIndices,
        //stripIndices, 
        Textures.getTexture("terrainTexture")
        );

      terrainModel->useTriangleStrips(true);
    } else {
        terrainModel = new Model(
            meshVertices, 
            this->quadIndices,
            Textures.getTexture("terrainTexture")
        );

        terrainModel->useTriangleStrips(false);
    }
}

void TerrainMeshGenerator::generateStripIndices() {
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
}

void TerrainMeshGenerator::generateQuadIndices() {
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
}

void TerrainMeshGenerator::generateTerrainUV() {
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
}

void TerrainMeshGenerator::generateVertexAttributes() {
    
    calculateTangentsBitangents();
    calculateSmoothNormals();
}

void TerrainMeshGenerator::calculateTangentsBitangents() {
    
    // Initialize tangents and bitangents vectors
    tangents.resize(vertices.size(), glm::vec3(0.0f));
    bitangents.resize(vertices.size(), glm::vec3(0.0f));

    std::vector<int> vertexContributions(vertices.size(), 0);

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
        for (int j = 0; j < 3; ++j) {
            unsigned int idx = quadIndices[i + j];
            tangents[idx] += tangent;
            bitangents[idx] += bitangent;
            vertexContributions[idx]++;
        }
    }

    // Normalize and orthogonalize the tangents and bitangents
    for (size_t i = 0; i < vertices.size(); ++i) {

        if (vertexContributions[i] > 0) {
            tangents[i] /= static_cast<float>(vertexContributions[i]);
            bitangents[i] /= static_cast<float>(vertexContributions[i]);
        }

        glm::vec3 normal = glm::normalize(glm::cross(tangents[i], bitangents[i]));
        
        tangents[i] = glm::normalize(tangents[i] - normal * glm::dot(normal, tangents[i]));
        bitangents[i] = glm::normalize(bitangents[i]);

        // Ensure right-handed coordinate system
        if (glm::dot(glm::cross(normal, tangents[i]), bitangents[i]) < 0.0f) {
            tangents[i] = -tangents[i];
        }
    }
}

void TerrainMeshGenerator::calculateSmoothNormals() {
    std::unordered_set<unsigned int> visitedVertices;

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