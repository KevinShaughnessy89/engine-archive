#include "core/PrecompiledHeader.hpp"
// #pragma once

// 
// #include "environment/TerrainMeshGeneratorStructs.hpp"
// #include "rendering/MeshStructs.hpp"

// class TerrainMeshGenerator;

// struct WeldKey {
//     int64_t idx, idy, idz;  // quantized position
//     int64_t idu, idv;       // quantized UV if UV-sensitive welding is desired

//     bool operator==(WeldKey const& o) const {
//         return idx == o.idx && idy == o.idy && idz == o.idz && idu == o.idu && idv == o.idv;
//     }
// };

// struct QuantizedPositionHash {
//     std::size_t operator()(const WeldKey& key) const noexcept {
//         // Boost-like hash combination
//         auto h = std::hash<int64_t>{}(key.idx);
//         h ^= std::hash<int64_t>{}(key.idy) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
//         h ^= std::hash<int64_t>{}(key.idz) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
//         h ^= std::hash<int64_t>{}(key.idu) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
//         h ^= std::hash<int64_t>{}(key.idv) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
//         return h;
//     }
// };

// class GlobalVertexPool {
//    public:
//     explicit GlobalVertexPool(float eps = 1e-3f);

//     // Quantize world position into a WeldKey (UVs zeroed here).
//     WeldKey quantize(const glm::vec4& worldPosition) const;

//     // Add a single MeshVertex, merging if a quantized equivalent already exists.
//     // Returns the index of the unique (possibly merged) vertex.
//     unsigned int addVertex(const MeshVertex& meshVertex);
//     MeshVertex getVertex(const int index);
//     void addVertexRemap(int worldX, int worldZ, unsigned int globalIndex);
//     unsigned int getVertexRemap(int worldX, int worldZ);

//     // Process an arbitrary mesh given as vertex list and index list (e.g., for edge welding).
//     // After calling this, you can query unique vertices, remapped indices, and the
//     // per-original-vertex remap.

//     void clear();

//     std::vector<MeshVertex>& getGlobalVertices();
//     std::vector<unsigned int>& getGlobalIndices();

//     // For edge-pair logic: map each input vertex to its welded unique-vertex index.

//    private:
//     std::unordered_map<WeldKey, unsigned int, QuantizedPositionHash> snappedPositions;
//     TerrainMeshData meshData;
//     float epsilon;
//     std::mutex welderMutex;
//     std::unordered_map<glm::ivec2, unsigned int, PairHash_1> vertexRemap;
// };
