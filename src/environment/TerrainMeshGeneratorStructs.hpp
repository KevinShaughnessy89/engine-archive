#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/MeshStructs.hpp"

class Texture;
class TerrainTriangle;

struct TerrainMeshData {
    std::vector<MeshVertex> meshVertices;
    std::vector<unsigned int> rightEdgeIndices;
    std::vector<unsigned int> bottomEdgeIndices;
    std::vector<unsigned int> topEdgeIndices;
    std::vector<unsigned int> leftEdgeIndices;
    std::vector<unsigned int> globalIndices;
    std::vector<unsigned int> localIndices;
    std::vector<glm::vec3> normalMap;
    std::vector<bool> isBoundaryVertex;
    std::vector<std::vector<float>> heightMap;
    std::vector<Texture*> textures;
    std::vector<TerrainTriangle*> triangles;
    std::unordered_map<unsigned int, unsigned int> globalToLocalIndex;
};

struct ChunkData {
    int triangleCount;  // Number of triangles per side (chunk resolution)
    int minX, maxX, minZ, maxZ;

    ChunkData(int triangleCount, int minX, int maxX, int minZ, int maxZ)
        : triangleCount(triangleCount), minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ) {}
};
