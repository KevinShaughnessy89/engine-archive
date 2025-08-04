#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/MeshStructs.hpp"

class Texture;
class Terraunsigned intriangle;

struct TerrainMeshData {
    std::vector<MeshVertex> meshVertices;
    std::vector<MeshVertex> rightEdgeVertices;
    std::vector<MeshVertex> bottomEdgeVertices;
    std::vector<MeshVertex> topEdgeVertices;
    std::vector<MeshVertex> leftEdgeVertices;
    std::vector<unsigned int> rightEdgeIndices;
    std::vector<unsigned int> bottomEdgeIndices;
    std::vector<unsigned int> topEdgeIndices;
    std::vector<unsigned int> leftEdgeIndices;
    std::vector<unsigned int> indices;
    std::vector<glm::vec3> normalMap;
    std::vector<bool> isBoundaryVertex;
    std::vector<std::vector<float>> heightMap;
    std::vector<Texture*> textures;
    std::vector<TerrainTriangle*> triangles;
};

struct ChunkData {
    int triangleCount;  // Number of triangles per side (chunk resolution)
    int minX, maxX, minZ, maxZ;

    ChunkData(int triangleCount, int minX, int maxX, int minZ, int maxZ)
        : triangleCount(triangleCount), minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ) {}
};
