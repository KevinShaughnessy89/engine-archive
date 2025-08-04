#pragma once

#include <glm/vec2.hpp>
#include <unordered_map>
#include <vector>

// Forward declarations
struct MeshVertex;
struct TerrainMeshData;
struct Chunk;

#include "MeshWelder.hpp"

struct ProcessedEdgePair {
    std::vector<MeshVertex> edgeAVertices;
    std::vector<unsigned int> edgeAIndices;
    std::vector<MeshVertex> edgeBVertices;
    std::vector<unsigned int> edgeBIndices;
};

class SmoothMeshProcessor {
   public:
    MeshWelder welder;
    std::vector<unsigned int> indices;

    // Processes mesh and updates internal deduplicated vertices & indices.
    void processMesh(const TerrainMeshData& inputData);

    void processChunksInOrder(std::unordered_map<glm::ivec2, Chunk*>& chunkGrid,
                              glm::ivec2 worldMin, glm::ivec2 worldMax);

    ProcessedEdgePair processEdgePair(std::vector<MeshVertex>& edgeAVertices,
                                      const std::vector<unsigned int>& edgeAIndices,
                                      std::vector<MeshVertex>& edgeBVertices,
                                      const std::vector<unsigned int>& edgeBIndices,
                                      MeshWelder& welder);

    // Specific usage for the right edge between center and right chunks.
    void processRightEdge(Chunk* chunkCenter, Chunk* chunkRight);

    void processBottomEdge(Chunk* chunkCenter, Chunk* chunkBottom);

    const std::vector<MeshVertex>& getVertices() const;
    const std::vector<unsigned int>& getIndices() const;

   private:
    int triangleCount = 0;  // should be set appropriately before usage
};
