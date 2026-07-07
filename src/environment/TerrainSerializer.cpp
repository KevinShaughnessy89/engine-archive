#include "TerrainSerializer.hpp"

#include <array>
#include <filesystem>
#include <iostream>

#include "core/PrecompiledHeader.hpp"

TerrainSerializer::TerrainSerializer() {
}

bool TerrainSerializer::fileExists(const glm::ivec2& gridCoords) {
    std::string chunkPath = getChunkFilepath(gridCoords);

    return std::filesystem::exists(chunkPath) && std::filesystem::file_size(chunkPath) > 0;
}

void TerrainSerializer::serialize(const TerrainMeshData& meshData) {
    if (fileExists(meshData.gridCoords)) {
        std::cout << "Terrain serialization data already exists" << std::endl;
        return;
    }
    auto chunkPath = getChunkFilepath(meshData.gridCoords);

    flatbuffers::FlatBufferBuilder builder;

    std::vector<Engine::MeshVertex> meshVertices;
    meshVertices.reserve(meshData.meshVertices.size());
    for (const auto& v : meshData.meshVertices) {
        meshVertices.emplace_back(
            Engine::Vec4(v.position.x, v.position.y, v.position.z, v.position.w),
            Engine::Vec3(v.normal.x, v.normal.y, v.normal.z),
            Engine::Vec2(v.texCoords.x, v.texCoords.y),
            Engine::Vec3(v.tangent.x, v.tangent.y, v.tangent.z),
            Engine::Vec3(v.bitangent.x, v.bitangent.y, v.bitangent.z));
    }

    std::vector<Engine::Triangle> triangles;
    triangles.reserve(meshData.triangles.size());
    for (const auto& tri : meshData.triangles) {
        std::array<Engine::Vec3, 3> verts = {
            Engine::Vec3(tri.vertices[0].x, tri.vertices[0].y, tri.vertices[0].z),
            Engine::Vec3(tri.vertices[1].x, tri.vertices[1].y, tri.vertices[1].z),
            Engine::Vec3(tri.vertices[2].x, tri.vertices[2].y, tri.vertices[2].z)};
        std::array<uint32_t, 3> idx = {tri.indices[0], tri.indices[1], tri.indices[2]};
        triangles.emplace_back(flatbuffers::span<const Engine::Vec3, 3>(verts.data(), 3),
                               flatbuffers::span<const uint32_t, 3>(idx.data(), 3));
    }

    std::vector<flatbuffers::Offset<Engine::FloatRow>> heightMapRows;
    heightMapRows.reserve(meshData.heightMap2D.size());
    for (const auto& row : meshData.heightMap2D) {
        heightMapRows.push_back(Engine::CreateFloatRowDirect(builder, &row));
    }

    Engine::IVec2 gridCoords(meshData.gridCoords.x, meshData.gridCoords.y);

    auto terrainMeshData = Engine::CreateTerrainMeshDataDirect(
        builder, meshData.minX, meshData.minZ, meshData.maxX, meshData.maxZ, &gridCoords,
        meshData.currentSeed, &meshVertices, &meshData.indices, &heightMapRows,
        &meshData.normalHeightMap, &triangles, meshData.minHeight, meshData.maxHeight);

    builder.Finish(terrainMeshData);

    std::ofstream file(chunkPath, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed opening file at " << chunkPath << std::endl;
        return;
    }
    file.write(reinterpret_cast<char*>(builder.GetBufferPointer()), builder.GetSize());
}

TerrainMeshData TerrainSerializer::deserialize(const glm::ivec2& gridCoords) {
    auto chunkPath = getChunkFilepath(gridCoords);

    std::ifstream in(chunkPath, std::ios::binary | std::ios::ate);
    if (!in.is_open()) {
        std::cerr << "Error opening terrain serialization data file for deserialization."
                  << std::endl;
        return {};
    }
    size_t size = in.tellg();
    in.seekg(0);

    std::vector<uint8_t> buffer(size);
    in.read(reinterpret_cast<char*>(buffer.data()), size);

    const Engine::TerrainMeshData* data = Engine::GetTerrainMeshData(buffer.data());

    TerrainMeshData meshData;
    meshData.minX = data->minX();
    meshData.minZ = data->minZ();
    meshData.maxX = data->maxX();
    meshData.maxZ = data->maxZ();
    meshData.gridCoords = glm::ivec2(data->gridCoords()->x(), data->gridCoords()->y());
    meshData.currentSeed = data->currentSeed();
    meshData.minHeight = data->minHeight();
    meshData.maxHeight = data->maxHeight();

    auto verts = data->meshVertices();
    meshData.meshVertices.reserve(verts->size());
    for (const auto* v : *verts) {
        meshData.meshVertices.emplace_back(
            glm::vec4(v->position().x(), v->position().y(), v->position().z(), v->position().w()),
            glm::vec3(v->normal().x(), v->normal().y(), v->normal().z()),
            glm::vec2(v->texCoords().x(), v->texCoords().y()),
            glm::vec3(v->tangent().x(), v->tangent().y(), v->tangent().z()),
            glm::vec3(v->bitangent().x(), v->bitangent().y(), v->bitangent().z()));
    }

    auto indices = data->indices();
    meshData.indices.assign(indices->begin(), indices->end());

    auto heightMap2D = data->heightMap2D();
    meshData.heightMap2D.reserve(heightMap2D->size());
    for (const auto* row : *heightMap2D) {
        meshData.heightMap2D.emplace_back(row->values()->begin(), row->values()->end());
    }

    auto normalHeightMap = data->normalHeightMap();
    meshData.normalHeightMap.assign(normalHeightMap->begin(), normalHeightMap->end());

    auto triangles = data->triangles();
    meshData.triangles.reserve(triangles->size());
    for (const auto* tri : *triangles) {
        const auto* triVerts = tri->vertices();
        const auto* triIndices = tri->indices();

        TriangleEntityBuilder builder;
        builder.addData(
            glm::vec3(triVerts->Get(0)->x(), triVerts->Get(0)->y(), triVerts->Get(0)->z()),
            glm::vec3(triVerts->Get(1)->x(), triVerts->Get(1)->y(), triVerts->Get(1)->z()),
            glm::vec3(triVerts->Get(2)->x(), triVerts->Get(2)->y(), triVerts->Get(2)->z()),
            triIndices->Get(0), triIndices->Get(1), triIndices->Get(2));
        meshData.triangles.push_back(builder);
    }

    return meshData;
}

std::string TerrainSerializer::getChunkFilepath(const glm::ivec2& gridCoords) {
    return Config::ProjectRootDir + "/assets/terrain_mesh/terrain_data_" +
           std::to_string(gridCoords.x) + "_" + std::to_string(gridCoords.y) + ".bin";
}
