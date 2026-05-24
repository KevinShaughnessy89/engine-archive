#pragma once
#include "core/PrecompiledHeader.hpp"

#include "TerrainFileHeader.hpp"
#include "common/PairHash.hpp"
#include "rendering/MeshStructs.hpp"

class Terrain;
class Model;
class TerrainTriangle;

struct MeshVertexBlob {
    float px, py, pz, pw;
    float nx, ny, nz;
    float u, v;
    float tx, ty, tz;
    float bx, by, bz;
};

struct TerrainTriangleBlob {
    float vax, vay, vaz, vbx, vby, vbz, vca, vcy, vcz;
    int index1, index2, index3;
};

static_assert(std::is_trivially_copyable_v<MeshVertexBlob>);
static_assert(std::is_standard_layout_v<MeshVertexBlob>);

class TerrainSerializer {
   public:
    TerrainSerializer();
    bool fileExists();
    void serialize(Terrain* terrain);
    Terrain* deserialize(const glm::ivec2& gridCoords);
    void generateDataIndex();

    std::vector<MeshVertex> fromBlobMeshVertices(std::vector<MeshVertexBlob> blobData);

    std::vector<MeshVertexBlob> toBlobMeshVertices(Model* model);

    std::vector<TerrainTriangle*> fromBlobTerrainTriangles(
        std::vector<TerrainTriangleBlob> terrainTriangles);

    std::vector<TerrainTriangleBlob> toBlobTerrainTriangles(
        std::vector<TerrainTriangle*> terrainTriangles);

    std::unordered_map<glm::ivec2, TerrainFileIndexEntry, PairHash_1> dataIndex;
    bool fileDataExists = false;
};
