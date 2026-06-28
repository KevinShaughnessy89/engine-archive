#include "TerrainSerializer.hpp"

#include <filesystem>
#include <iostream>

#include "StaticGeometrySource.hpp"
#include "core/PrecompiledHeader.hpp"
#include "rendering/MeshStructs.hpp"

TerrainSerializer::TerrainSerializer() {
    if (fileExists()) {
        fileDataExists = true;
    }
}

bool TerrainSerializer::fileExists() {
    return std::filesystem::exists(dataFilepath) && std::filesystem::file_size(dataFilepath) > 0;
}

void TerrainSerializer::serialize(StaticGeometrySource* terrain) {
    if (!fileDataExists) return;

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

    std::ofstream file(dataFilepath, std::ios::binary);
    file.write(reinterpret_cast<char*>(builder.GetBufferPointer()), builder.GetSize());
}

std::vector<glm::vec3> TerrainSerializer::deserializeMeshVertices(const glm::ivec2& gridCoords) {
    std::ifstream in("mesh.bin", std::ios::binary | std::ios::ate);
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