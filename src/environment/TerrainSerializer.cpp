#include "TerrainSerializer.hpp"

#include <filesystem>
#include <iostream>

#include "StaticGeometrySource.hpp"
#include "core/PrecompiledHeader.hpp"
#include "rendering/MeshStructs.hpp"

TerrainSerializer::TerrainSerializer() {
}

bool TerrainSerializer::fileExists(const glm::ivec2& gridCoords) {
    std::string chunkPath = getChunkFilepath(gridCoords);

    return std::filesystem::exists(chunkPath) && std::filesystem::file_size(chunkPath) > 0;
}

void TerrainSerializer::serialize(StaticGeometrySource* terrain, glm::ivec2 gridCoords) {
    if (fileExists(gridCoords)) {
        std::cout << "Terrain serialization data already exists" << std::endl;
        return;
    }
    std::string dataFilepath = Config::ProjectRootDir + "/assets/terrain_data.bin";
    auto chunkPath = getChunkFilepath(gridCoords);

    flatbuffers::FlatBufferBuilder builder;

    Model* terrainModel = terrain->getModel();
    std::vector<MeshVertex> meshVertices = terrainModel->getMeshVertices();

    std::vector<Engine::Vec3> vertices;
    std::vector<unsigned int> indices = terrainModel->getIndices();

    for (const auto& vertex : meshVertices) {
        vertices.emplace_back(
            Engine::Vec3(vertex.position.x, vertex.position.y, vertex.position.z));
    }

    auto v = builder.CreateVectorOfStructs(vertices);
    auto i = builder.CreateVector(indices);

    auto mesh = Engine::CreateMesh(builder, v, i);

    builder.Finish(mesh);

    std::ofstream file(chunkPath, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed opening file at " << dataFilepath << std::endl;
        return;
    }
    file.write(reinterpret_cast<char*>(builder.GetBufferPointer()), builder.GetSize());
}

std::vector<glm::vec3> TerrainSerializer::deserializeMeshVertices(const glm::ivec2& gridCoords) {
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

    auto mesh = Engine::GetMesh(buffer.data());

    auto verts = mesh->vertices();
    std::vector<glm::vec3> glmVertices;

    for (size_t i = 0; i < verts->size(); i++) {
        const auto& v = verts->Get(i);
        glmVertices.emplace_back(v->x(), v->y(), v->z());
    }

    return glmVertices;
}

std::string TerrainSerializer::getChunkFilepath(const glm::ivec2& gridCoords) {
    return Config::ProjectRootDir + "/assets/terrain_mesh/terrain_data_" +
           std::to_string(gridCoords.x) + "_" + std::to_string(gridCoords.y) + ".bin";
}