#pragma once
#include <limits>

#include "TriangleEntityBuilder.hpp"
#include "core/PrecompiledHeader.hpp"
#include "rendering/MeshStructs.hpp"

class Texture;
class TerrainTriangle;

struct TerrainMeshData {
    int minX, minZ, maxX, maxZ;
    glm::ivec2 gridCoords =
        glm::ivec2(std::numeric_limits<int>::infinity(), std::numeric_limits<int>::infinity());
    uint32_t currentSeed;
    std::vector<MeshVertex> meshVertices;
    std::vector<unsigned int> indices;
    std::vector<std::vector<float>> heightMap2D;
    std::vector<float> normalHeightMap;
    std::vector<Texture*> textures;
    std::vector<TriangleEntityBuilder> triangles;
    float minHeight = std::numeric_limits<float>::max();
    float maxHeight = std::numeric_limits<float>::lowest();
};

struct ChunkData {
    int minX, maxX, minZ, maxZ;

    ChunkData(int triangleCount, int minX, int maxX, int minZ, int maxZ)
        : minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ) {}
};
