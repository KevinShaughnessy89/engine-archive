#include "core/PrecompiledHeader.hpp"
#include "TerrainSerializer.hpp"

#include <filesystem>
#include <iostream>

#include "HeightMapGenerator.hpp"
#include "Terrain.hpp"
#include "TerrainGrid.hpp"
#include "TerrainMeshGenerator.hpp"
#include "TerrainTriangle.hpp"
#include "core/Config.hpp"
#include "core/Core.hpp"
#include "environment/ChunkManager.hpp"
#include "rendering/MeshStructs.hpp"
#include "rendering/Model.hpp"

TerrainSerializer::TerrainSerializer() {
    if (fileExists()) {
        generateDataIndex();
        fileDataExists = true;
    }
}

bool TerrainSerializer::fileExists() {
    std::string dataFilePath = Config::ProjectRootDir + "/assets/terrain_data.bin";
    std::string indexFilePath = Config::ProjectRootDir + "/assets/terrain_data_index.bin";

    return std::filesystem::exists(dataFilePath) && std::filesystem::file_size(dataFilePath) > 0 &&
           std::filesystem::exists(indexFilePath) && std::filesystem::file_size(indexFilePath) > 0;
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
                                          t->indices[0], t->indices[1], t->indices[2]});
    }

    return out;
}

std::vector<TerrainTriangle*> TerrainSerializer::fromBlobTerrainTriangles(
    std::vector<TerrainTriangleBlob> terrainTriangles) {
    std::vector<TerrainTriangle*> out;
    out.reserve(terrainTriangles.size());

    for (const auto t : terrainTriangles) {
        std::cout << "indices: " << t.index1 << ", " << t.index2 << ", " << t.index3 << std::endl;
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

    std::vector<std::vector<float>>& heightMap =
        Chunks.genPipeline.terrainMeshGenerator->heightMapGenerator->heightMap;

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
    header.seed = Chunks.genPipeline.terrainMeshGenerator->currentSeed;
    header.triangleCount = Chunks.genPipeline.terrainMeshGenerator->triangleCount;

    uint64_t startIndexPosition = data.tellp();

    data.write(reinterpret_cast<char*>(&header), sizeof(header));

    data.write(reinterpret_cast<const char*>(modelBlobData.data()),
               modelBlobData.size() * sizeof(modelBlobData[0]));
    data.write(reinterpret_cast<const char*>(terrainTriangleBlobData.data()),
               terrainTriangleBlobData.size() * sizeof(terrainTriangleBlobData[0]));

    uint64_t endIndexPosition = data.tellp();

    index.write(reinterpret_cast<char*>(&terrain->minX), sizeof(uint32_t));
    index.write(reinterpret_cast<char*>(&terrain->minZ), sizeof(uint32_t));
    index.write(reinterpret_cast<char*>(&startIndexPosition), sizeof(uint64_t));
    uint64_t dataSize = endIndexPosition - startIndexPosition;
    index.write(reinterpret_cast<char*>(&dataSize), sizeof(uint64_t));
}

Terrain* TerrainSerializer::deserialize(const glm::ivec2& gridCoords) {
    std::ifstream data(Config::ProjectRootDir + "/assets/terrain_data.bin", std::ios::binary);

    if (!data) {
        std::cerr << "EOF or failed to load input stream for terrain serialization." << std::endl;
        return nullptr;
    }

    uint64_t dataOffset = dataIndex[gridCoords].dataOffset;
    uint64_t dataSize = dataIndex[gridCoords].dataSize;

    data.seekg(dataOffset, std::ios::beg);

    TerrainFileHeader header{};

    data.read(reinterpret_cast<char*>(&header), sizeof(header));

    if (header.magic != TERRAIN_MAGIC) {
        std::cerr
            << "Terrain magic number is corrupt. Check that the terrain_data file is still valid."
            << std::endl;
        return nullptr;
    }

    // Create model
    std::vector<MeshVertexBlob> modelBlobData;
    modelBlobData.resize(header.vertexCount);

    data.read(reinterpret_cast<char*>(modelBlobData.data()),
              modelBlobData.size() * sizeof(MeshVertexBlob));

    Model* terrainModel = new Model(fromBlobMeshVertices(modelBlobData));
    terrainModel->useTriangleStrips(true);

    // Create TerrainTriangle vector

    std::vector<TerrainTriangleBlob> terrainTrianglesBlobData;
    terrainTrianglesBlobData.resize(header.triangleCount);

    data.read(reinterpret_cast<char*>(terrainTrianglesBlobData.data()),
              terrainTrianglesBlobData.size() * sizeof(TerrainTriangleBlob));

    std::vector<TerrainTriangle*> terrainTriangles =
        fromBlobTerrainTriangles(terrainTrianglesBlobData);

    // Create TerrainGrid

    TerrainGrid* terrainGrid =
        new TerrainGrid(header.gridSize, glm::vec2(header.worldMinX, header.worldMaxX),
                        glm::vec2(header.worldMinZ, header.worldMaxZ), terrainTriangles);

    Terrain* terrain =
        new Terrain(terrainModel, terrainTriangles, terrainGrid, header.gridSize, header.worldMinX,
                    header.worldMaxX, header.worldMinZ, header.worldMaxZ, header.seed);

    return terrain;
}

void TerrainSerializer::generateDataIndex() {
    std::ifstream index(Config::ProjectRootDir + "/assets/terrain_data_index.bin",
                        std::ios::binary);

    if (!index) {
        return;
    }

    TerrainFileIndexEntry entry{};

    while (index.read(reinterpret_cast<char*>(&entry), sizeof(entry))) {
        dataIndex[glm::ivec2(entry.gridX, entry.gridZ)] = entry;
    }

    std::cout << "Generated terrain binary data index." << std::endl;
}
