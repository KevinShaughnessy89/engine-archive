#pragma once

#include <cmath>
#include <cstdint>
#include <functional>
#include <glm/gtc/epsilon.hpp>
#include <glm/gtx/norm.hpp>  // for normalize
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <unordered_map>
#include <vector>

// Forward declarations (defined elsewhere)
struct MeshVertex;
struct TerrainMeshData;
namespace glm {
struct ivec2;
}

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
    WeldKey quantize(const glm::vec3& worldPosition) const;

    // Add a single MeshVertex, merging if a quantized equivalent already exists.
    // Returns the index of the unique (possibly merged) vertex.
    int addVertex(const MeshVertex& meshVertex);

    // Process an arbitrary mesh given as vertex list and index list (e.g., for edge welding).
    // After calling this, you can query unique vertices, remapped indices, and the
    // per-original-vertex remap.
    void processMesh(const std::vector<MeshVertex>& inputVertices,
                     const std::vector<int>& inputIndices);

    void clear();

    const std::vector<MeshVertex>& getUniqueVertices() const;
    const std::vector<unsigned int>& getIndices() const;

    // For edge-pair logic: map each input vertex to its welded unique-vertex index.
    const std::vector<int>& getLastVertexRemap() const;

   private:
    std::unordered_map<WeldKey, unsigned int, QuantizedPositionHash> snappedPositions;
    std::vector<MeshVertex> uniqueVertices;
    std::vector<unsigned int>
        outputIndices;  // remapped indices corresponding to inputIndices from last processMesh
    std::vector<int> lastVertexRemap;  // per-input-vertex to unique vertex index
    float epsilon;
};
