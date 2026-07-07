#pragma once
#include "TriangleSerializationSchema_generated.h"
#include "core/PrecompiledHeader.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"

class TerrainSerializer {
   public:
    TerrainSerializer();
    bool fileExists(const glm::ivec2& gridCoords);
    void serialize(const TerrainMeshData& meshData);
    TerrainMeshData deserialize(const glm::ivec2& gridCoords);
    std::string getChunkFilepath(const glm::ivec2& gridCoords);
};
