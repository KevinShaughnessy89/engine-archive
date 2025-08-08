#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/MeshStructs.hpp"

class Texture;
class TerrainTriangle;

struct TerrainMeshData {
    int minX, minZ, maxX, maxZ;
    std::vector<MeshVertex> meshVertices;
    std::vector<unsigned int> indices;
    std::vector<std::vector<float>> heightMap2D;
    std::vector<float> normalHeightMap;
    std::vector<Texture*> textures;
    std::vector<TerrainTriangle*> triangles;
};

struct ChunkData {
    int triangleCount;  // Number of triangles per side (chunk resolution)
    int minX, maxX, minZ, maxZ;

    ChunkData(int triangleCount, int minX, int maxX, int minZ, int maxZ)
        : triangleCount(triangleCount), minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ) {}
};
