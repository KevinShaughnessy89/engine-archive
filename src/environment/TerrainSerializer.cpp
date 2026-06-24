#include "core/PrecompiledHeader.hpp"
#include "TerrainSerializer.hpp"

#include <filesystem>
#include <iostream>

#include "HeightMapGenerator.hpp"
#include "StaticGeometrySource.hpp"
#include "TriangleGrid.hpp"
#include "TerrainMeshGenerator.hpp"
#include "Triangle.hpp"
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

std::vector<glm::vec3> TerrainSerializer::fromBlobMeshVertices(std::vector<MeshVertexBlob> blobData) {

    std::vector<glm::vec3> out;

    for (const auto v : blobData) {
        out.emplace_back(glm::vec3(v.px, v.py, v.pz));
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
        //std::cout << "indices: " << t.index1 << ", " << t.index2 << ", " << t.index3 << std::endl;
        out.emplace_back(
            new TerrainTriangle(glm::vec3(t.vax, t.vay, t.vaz), glm::vec3(t.vbx, t.vby, t.vbz),
                                glm::vec3(t.vca, t.vcy, t.vcz), t.index1, t.index2, t.index3,
                            nullptr, nullptr, nullptr));
    }

    return out;
}

void TerrainSerializer::serialize(Terrain* terrain) {
    std::string dataFilePath = Config::ProjectRootDir + "/assets/terrain_data.bin";
    std::string indexFilePath = Config::ProjectRootDir + "/assets/terrain_data_index.bin";

    // Create the files if they don't exist
    if (!std::filesystem::exists(dataFilePath)) {
        std::ofstream create(dataFilePath, std::ios::binary);
    }
    if (!std::filesystem::exists(indexFilePath)) {
        std::ofstream create(indexFilePath, std::ios::binary);
    }

    std::fstream data(dataFilePath, std::ios::binary | std::ios::in | std::ios::out);
    data.seekp(0, std::ios::end);

    std::fstream index(indexFilePath, std::ios::binary | std::ios::in | std::ios::out);
    index.seekp(0, std::ios::end);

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

    int32_t gridX = terrain->minX / 10; // should be kept in sync with Chunk::size and ChunkManager::gridSize
    int32_t gridZ = terrain->minZ / 10; // should be kept in sync with Chunk::size and ChunkManager::gridSize

    index.write(reinterpret_cast<char*>(&gridX), sizeof(int32_t));
    index.write(reinterpret_cast<char*>(&gridZ), sizeof(int32_t));
    index.write(reinterpret_cast<char*>(&startIndexPosition), sizeof(uint64_t));
    uint64_t dataSize = endIndexPosition - startIndexPosition;
    index.write(reinterpret_cast<char*>(&dataSize), sizeof(uint64_t));
}
std::vector<glm::vec3> TerrainSerializer::deserializeMeshVertices(const glm::ivec2& gridCoords) {
    TerrainFileReader reader(gridCoords, dataIndex);
    if (!reader.isValid()) return {};

    auto& data = reader.stream();
    const auto& header = reader.header();

    std::vector<MeshVertexBlob> blobs(header.vertexCount);
    data.read(reinterpret_cast<char*>(blobs.data()), blobs.size() * sizeof(MeshVertexBlob));

    return fromBlobMeshVertices(blobs);
}

std::vector<TerrainTriangle*> TerrainSerializer::deserializeTerrainTriangles(const glm::ivec2& gridCoords) {
    TerrainFileReader reader(gridCoords, dataIndex);
    if (!reader.isValid()) return {};

    auto& data = reader.stream();
    const auto& header = reader.header();

    // Skip past vertex data
    data.seekg(header.vertexCount * sizeof(MeshVertexBlob), std::ios::cur);

    std::vector<TerrainTriangleBlob> blobs(header.triangleCount);
    data.read(reinterpret_cast<char*>(blobs.data()), blobs.size() * sizeof(TerrainTriangleBlob));

    return fromBlobTerrainTriangles(blobs);
}

void TerrainSerializer::generateDataIndex() {
    std::ifstream index(Config::ProjectRootDir + "/assets/terrain_data_index.bin",
                        std::ios::binary);

    if (!index) {
        std::cerr << "Failed to load input stream for terrain data index." << std::endl;
        return;
    }

    TerrainFileIndexEntry entry{};

    while (index.read(reinterpret_cast<char*>(&entry), sizeof(entry))) {
        dataIndex[glm::ivec2(entry.gridX, entry.gridZ)] = entry;
    }

}
