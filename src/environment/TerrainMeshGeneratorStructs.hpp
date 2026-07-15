#pragma once
#include <limits>

#include "TriangleEntityBuilder.hpp"
#include "core/PrecompiledHeader.hpp"
#include "rendering/MeshStructs.hpp"

class Texture;
class TerrainTriangle;

struct TerrainMeshData {
    int minX, minZ, maxX, maxZ;
    glm::ivec2 gridCoords;
    uint32_t currentSeed;
    std::vector<glm::vec3> meshVertices_lod0;
    std::vector<glm::vec3> meshVertices_lod1;
    std::vector<glm::vec3> meshVertices_lod2;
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
