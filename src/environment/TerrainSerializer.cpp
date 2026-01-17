#include "TerrainSerializer.hpp"

#include <filesystem>
#include <iostream>

#include "Terrain.hpp"
#include "TerrainFileHeader.hpp"
#include "TerrainGrid.hpp"
#include "TerrainTriangle.hpp"
#include "core/Config.hpp"
#include "core/Core.hpp"
#include "environment/ChunkManager.hpp"
#include "rendering/MeshStructs.hpp"
#include "rendering/Model.hpp"

bool TerrainSerializer::fileExists() {
    std::string filePath = Config::ProjectRootDir + "/assets/terrain_data.bin";
    return std::filesystem::exists(filePath) && std::filesystem::file_size(filePath) > 0;
}

std::vector<MeshVertexBlob> TerrainSerializer::toBlobMeshVertices(Model* model) {
    std::vector<MeshVertexBlob> out;
    out.reserve(model->meshes[0]->vertices.size() + 1);

    for (const auto v : model->meshes[0]->vertices) {
        out.push_back({v.position.x, v.position.y, v.position.z, v.position.w, v.normal.x,
                       v.normal.y, v.normal.z, v.texCoords.x, v.texCoords.y, v.tangent.x,
                       v.tangent.y, v.tangent.z, v.bitangent.x, v.bitangent.y, v.bitangent.z});
    }

    return out;
}

std::vector<MeshVertex> TerrainSerializer::fromBlobMeshVertices(
    std::vector<MeshVertexBlob> blobData) {
    std::vector<MeshVertex> out;

    for (const auto v : blobData) {
        out.emplace_back(glm::vec4(v.px, v.py, v.pz, 0.f), glm::vec3(v.nx, v.ny, v.nz),
                         glm::vec2(v.u, v.v), glm::vec3(v.tx, v.ty, v.tz),
                         glm::vec3(v.bx, v.by, v.bz));
    }

    return out;
}

std::vector<TerrainTriangleBlob> TerrainSerializer::toBlobTerrainTriangles(
    std::vector<TerrainTriangle*> terrainTriangles) {
    std::vector<TerrainTriangleBlob> out;
    out.reserve(terrainTriangles.size());

    for (TerrainTriangle* t : terrainTriangles) {
        out.push_back(TerrainTriangleBlob{t->vertices[0].x, t->vertices[0].y, t->vertices[0].z,
                                          t->vertices[1].x, t->vertices[1].y, t->vertices[1].z,
                                          t->vertices[2].x, t->vertices[2].y, t->vertices[2].z,
                                          t->indexA, t->indexB, t->indexC});
    }

    return out;
}

std::vector<TerrainTriangle*> TerrainSerializer::fromBlobTerrainTriangles(
    std::vector<TerrainTriangleBlob> terrainTriangles) {
    std::vector<TerrainTriangle*> out;
    out.reserve(terrainTriangles.size());

    for (const auto t : terrainTriangles) {
        out.emplace_back(
            new TerrainTriangle(glm::vec3(t.vax, t.vay, t.vaz), glm::vec3(t.vbx, t.vby, t.vbz),
                                glm::vec3(t.vca, t.vcy, t.vcz), t.index1, t.index2, t.index3));
    }

    return out;
}

void TerrainSerializer::serialize(Terrain* terrain) {
    std::string dataFilePath = Config::ProjectRootDir + "/assets/terrain_data.bin";
    std::string indexFilePath = Config::ProjectRootDir + "/assets/terrain_data_index.bin";

    std::ofstream data(dataFilePath, std::ios::binary | std::ios::app | std::ios::out);
    std::ofstream index(indexFilePath, std::ios::binary | std::ios::app | std::ios::out);

    if (!data || !index) {
        std::cerr << "Failed to load output stream for terrain serialization." << std::endl;
        return;
    }

    std::vector<MeshVertexBlob> modelBlobData = toBlobMeshVertices(terrain->getModel());
    std::vector<TerrainTriangleBlob> terrainTriangleBlobData =
        toBlobTerrainTriangles(terrain->getTerrainTriangles());

    static int chunkCount = 0;

    TerrainFileHeader header{};
    header.magic = TERRAIN_MAGIC;
    header.vertexCount = modelBlobData.size();
    header.triangleCount = terrainTriangleBlobData.size();
    header.chunkCount = chunkCount++;
    header.gridSize = terrain->gridSize;
    header.worldMinX = terrain->minX;
    header.worldMaxX = terrain->maxX;
    header.worldMinZ = terrain->minZ;
    header.worldMaxZ = terrain->maxZ;

    uint64_t startIndexPosition = data.tellp();

    data.write(reinterpret_cast<char*>(&header), sizeof(header));

    data.write(reinterpret_cast<const char*>(modelBlobData.data()), modelBlobData.size() * 15);
    data.write(reinterpret_cast<const char*>(terrainTriangleBlobData.data()),
               terrainTriangleBlobData.size() * 6);

    uint64_t endIndexPosition = data.tellp();

    index.write(reinterpret_cast<char*>(terrain->minX), sizeof(uint32_t));
    index.write(reinterpret_cast<char*>(terrain->minZ), sizeof(uint32_t));
    index.write(reinterpret_cast<char*>(&startIndexPosition), sizeof(uint64_t));
    uint64_t dataSize = endIndexPosition - startIndexPosition;
    index.write(reinterpret_cast<char*>(&dataSize), sizeof(uint64_t));
}

Terrain* TerrainSerializer::deserializeNext() {
    std::ifstream in(Config::ProjectRootDir + "/assets/terrain_data.bin", std::ios::binary);

    if (!in) {
        std::cerr << "EOF or failed to load input stream for terrain serialization." << std::endl;
        return nullptr;
    }

    TerrainFileHeader header{};

    in.read(reinterpret_cast<char*>(&header), sizeof(header));

    if (header.magic != TERRAIN_MAGIC) {
        std::cerr
            << "Terrain magic number is corrupt. Check that the terrain_data file is still valid."
            << std::endl;
        return nullptr;
    }

    // Create model
    std::vector<MeshVertexBlob> modelBlobData;
    modelBlobData.reserve(header.vertexCount);

    in.read(reinterpret_cast<char*>(modelBlobData.data()),
            modelBlobData.size() * sizeof(MeshVertexBlob));

    Model* terrainModel = new Model(fromBlobMeshVertices(modelBlobData));

    // Create TerrainTriangle vector

    std::vector<TerrainTriangleBlob> terrainTrianglesBlobData;
    terrainTrianglesBlobData.reserve(header.triangleCount);

    in.read(reinterpret_cast<char*>(terrainTrianglesBlobData.data()),
            terrainTrianglesBlobData.size() * sizeof(TerrainTriangleBlob));

    std::vector<TerrainTriangle*> terrainTriangles =
        fromBlobTerrainTriangles(terrainTrianglesBlobData);

    // Create TerrainGrid

    TerrainGrid* terrainGrid =
        new TerrainGrid(header.gridSize, glm::vec2(header.worldMinX, header.worldMaxX),
                        glm::vec2(header.worldMinZ, header.worldMaxZ), terrainTriangles);

    return new Terrain(terrainModel, terrainTriangles, terrainGrid, header.gridSize,
                       header.worldMinX, header.worldMaxX, header.worldMinZ, header.worldMaxZ);
}

std::unordered_map<glm::ivec2, TerrainFileIndexEntry, PairHash_1> {
}