#include "environment/ChunkBuilder.hpp"

#include <memory>

#include "TerrainMeshGenerator.hpp"
#include "TriangleEntityBuilder.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/StaticGeometrySource.hpp"
#include "environment/TerrainConfig.hpp"
#include "rendering/Model.hpp"

ChunkBuilder::ChunkBuilder() {
}

std::unique_ptr<StaticGeometrySource> ChunkBuilder::generateTerrain(
    TerrainMeshGenerator* meshGenerator, TerrainMeshData meshData) {
    std::unique_ptr<Model> terrainModel = meshGenerator->createModelFromMeshData(meshData);

    std::vector<entt::entity> entities;
    for (const auto& triangle : meshData.triangles) {
        entities.push_back(triangle.buildEntity(Registry));
    }

    return std::make_unique<StaticGeometrySource>(
        std::move(terrainModel), entities, TerrainConfig::gridSize, meshData.minX, meshData.maxX,
        meshData.minZ, meshData.maxZ, TerrainConfig::triangleCount);
}