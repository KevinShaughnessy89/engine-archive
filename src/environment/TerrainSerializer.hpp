#pragma once
#include "StaticGeometrySource.hpp"
#include "TriangleSerializationSchema_generated.h"
#include "core/PrecompiledHeader.hpp"

class StaticGeometrySource;
class Model;

class TerrainSerializer {
   public:
    std::string dataFilepath = Config::ProjectRootDir + "/assets/terrain_data.bin";
    bool fileDataExists = false;

    TerrainSerializer();
    bool fileExists();
    void serialize(StaticGeometrySource* terrain);
    std::vector<glm::vec3> deserializeMeshVertices(const glm::ivec2& gridCoords);
};
