#pragma once
#include "StaticGeometrySource.hpp"
#include "TriangleSerializationSchema_generated.h"
#include "core/PrecompiledHeader.hpp"

class StaticGeometrySource;
class Model;

class TerrainSerializer {
   public:
    TerrainSerializer();
    bool fileExists(const glm::ivec2& gridCoords);
    void serialize(StaticGeometrySource* terrain, glm::ivec2 gridCoords);
    std::vector<glm::vec3> deserializeMeshVertices(const glm::ivec2& gridCoords);
    std::string getChunkFilepath(const glm::ivec2& gridCoords);
};
