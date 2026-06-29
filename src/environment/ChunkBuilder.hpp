#pragma once
#include "StaticGeometrySource.hpp"
#include "TerrainConfig.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"

class TerrainMeshGenerator;
class TerrainGrid;

static class ChunkBuilder {
   public:
    ChunkBuilder();

    static std::unique_ptr<StaticGeometrySource> ChunkBuilder::generateTerrain(
        TerrainMeshGenerator* meshGenerator, TerrainMeshData meshData);
};
