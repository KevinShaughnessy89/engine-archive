#pragma once

#include "core/PrecompiledHeader.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"
#include "rendering/MeshStructs.hpp"

struct WeldKey {
    int64_t idx, idy, idz;  // quantized position
    int64_t idu, idv;       // quantized UV if UV-sensitive welding is desired

    bool operator==(WeldKey const& o) const {
        return idx == o.idx && idy == o.idy && idz == o.idz && idu == o.idu && idv == o.idv;
    }
};

struct QuantizedPositionHash {
    std::size_t operator()(const WeldKey& key) const noexcept {
        // Boost-like hash combination
        auto h = std::hash<int64_t>{}(key.idx);
        h ^= std::hash<int64_t>{}(key.idy) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        h ^= std::hash<int64_t>{}(key.idz) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        h ^= std::hash<int64_t>{}(key.idu) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        h ^= std::hash<int64_t>{}(key.idv) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        return h;
    }
};

class MeshWelder {
   public:
    explicit MeshWelder(float eps = 1e-3f);

    // Quantize world position into a WeldKey (UVs zeroed here).
    WeldKey quantize(const glm::vec4& worldPosition) const;

    // Add a single MeshVertex, merging if a quantized equivalent already exists.
    // Returns the index of the unique (possibly merged) vertex.
    int addVertex(const MeshVertex& meshVertex);
    MeshVertex getVertex(const int index);

    // Process an arbitrary mesh given as vertex list and index list (e.g., for edge welding).
    // After calling this, you can query unique vertices, remapped indices, and the
    // per-original-vertex remap.

    void clear();

    const std::vector<MeshVertex>& getUniqueVertices() const;
    const std::vector<unsigned int>& getIndices() const;

    // For edge-pair logic: map each input vertex to its welded unique-vertex index.

   private:
    std::unordered_map<WeldKey, unsigned int, QuantizedPositionHash> snappedPositions;
    std::vector<MeshVertex> uniqueVertices;
    std::vector<unsigned int>
        outputIndices;  // remapped indices corresponding to inputIndices from last processMesh
    float epsilon;
    std::mutex welderMutex;
};
