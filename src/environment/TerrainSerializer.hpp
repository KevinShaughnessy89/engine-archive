#pragma once
#include "core/PrecompiledHeader.hpp"

#include "TerrainFileReader.hpp"
#include "TerrainFileHeader.hpp"
#include "common/PairHash.hpp"
#include "environment/StaticGeometrySource.hpp"
#include "rendering/MeshStructs.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"

class Terrain;
class Model;
class TerrainTriangle;

struct MeshVertexBlob {
    float px, py, pz, pw;
    float nx, ny, nz;
    float u, v;
    float tx, ty, tz;
    float bx, by, bz;

    friend std::ostream& operator<<(std::ostream& os, const MeshVertexBlob& vertex) {
        os << vertex.px << " " << vertex.py << " " << vertex.pz << " " << vertex.pw << " "
           << vertex.nx << " " << vertex.ny << " " << vertex.nz << " "
           << vertex.u  << " " << vertex.v << " "
           << vertex.tx << " " << vertex.ty << " " << vertex.tz << " "
           << vertex.bx << " " << vertex.by << " " << vertex.bz;
        return os;
    }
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
    void serialize(StaticGeometrySource* terrain);
    std::vector<glm::vec3> deserializeMeshVertices(const glm::ivec2& gridCoords);
    std::vector<Triangle*> deserializeTerrainTriangles(const glm::ivec2& gridCoords);    
    void generateDataIndex();

    std::vector<glm::vec3> fromBlobMeshVertices(std::vector<MeshVertexBlob> blobData);

    std::vector<MeshVertexBlob> toBlobMeshVertices(Model* model);

    std::vector<TerrainTriangle*> fromBlobTerrainTriangles(
        std::vector<TerrainTriangleBlob> terrainTriangles);

    std::vector<TerrainTriangleBlob> toBlobTerrainTriangles(
        std::vector<Triangle*> terrainTriangles);

    std::unordered_map<glm::ivec2, TerrainFileIndexEntry, PairHash_1, PairEqual_1> dataIndex;
    bool fileDataExists = false;
};
