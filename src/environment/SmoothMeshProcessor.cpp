#include "SmoothMeshProcessor.hpp"

#include <glm/vec2.hpp>

#include "ChunkManager.hpp"
#include "rendering/MeshStructs.hpp"

// Assumes definitions of Chunk and TerrainMeshData exist and contain the fields used.
void SmoothMeshProcessor::processMesh(const TerrainMeshData& inputData) {
    std::vector<int> vertexRemap;
    vertexRemap.resize(inputData.meshVertices.size());

    welder.clear();

    for (size_t i = 0; i < inputData.meshVertices.size(); ++i) {
        vertexRemap[i] = welder.addVertex(inputData.meshVertices[i]);
    }

    std::vector<unsigned int> newIndices;
    newIndices.reserve(inputData.indices.size());
    for (const auto& oldIndex : inputData.indices) {
        if (oldIndex >= 0 && static_cast<size_t>(oldIndex) < vertexRemap.size()) {
            newIndices.push_back(static_cast<unsigned int>(vertexRemap[oldIndex]));
        }
    }

    indices = std::move(newIndices);
}

ProcessedEdgePair SmoothMeshProcessor::processEdgePair(
    std::vector<MeshVertex>& edgeAVertices, const std::vector<unsigned int>& edgeAIndices,
    std::vector<MeshVertex>& edgeBVertices, const std::vector<unsigned int>& edgeBIndices,
    MeshWelder& localWelder) {
    int countA = static_cast<int>(edgeAVertices.size());
    int countB = static_cast<int>(edgeBVertices.size());
    if (countA == 0 && countB == 0) return;

    // Build combined vertex and index lists.
    std::vector<MeshVertex> combinedBoundaryVertices;
    combinedBoundaryVertices.reserve(countA + countB);
    combinedBoundaryVertices.insert(combinedBoundaryVertices.end(), edgeAVertices.begin(),
                                    edgeAVertices.end());
    combinedBoundaryVertices.insert(combinedBoundaryVertices.end(), edgeBVertices.begin(),
                                    edgeBVertices.end());

    std::vector<int> combinedBoundaryIndices;
    combinedBoundaryIndices.reserve(edgeAIndices.size() + edgeBIndices.size());
    // A indices (as-is)
    combinedBoundaryIndices.insert(combinedBoundaryIndices.end(), edgeAIndices.begin(),
                                   edgeAIndices.end());
    // B indices with offset
    int offsetB = countA;
    for (int idx : edgeBIndices) {
        combinedBoundaryIndices.push_back(idx + offsetB);
    }

    // Weld / deduplicate the combined boundary.
    localWelder.processMesh(combinedBoundaryVertices, combinedBoundaryIndices);
    const auto& weldedVertices = localWelder.getUniqueVertices();
    const auto& vertexRemap = localWelder.getLastVertexRemap();

    // Split welded results back into each edge's vertex list.
    std::vector<MeshVertex> outVerticesA;
    std::vector<MeshVertex> outVerticesB;
    outVerticesA.reserve(countA);
    outVerticesB.reserve(countB);

    for (int i = 0; i < countA; ++i) {
        int weldedIndex = vertexRemap[i];
        outVerticesA.push_back(weldedVertices[weldedIndex]);
    }
    for (int i = 0; i < countB; ++i) {
        int weldedIndex = vertexRemap[offsetB + i];
        outVerticesB.push_back(weldedVertices[weldedIndex]);
    }

    const auto& updatedIndices = localWelder.getIndices();

    std::vector<unsigned int> outIndicesA;
    std::vector<unsigned int> outIndicesB;

    for (int i = 0; i < countA; ++i) {
        outIndicesA.push_back(updatedIndices[i]);
    }
    for (int i = 0; i < countB; ++i) {
        outIndicesB.push_back(updatedIndices[i + offsetB]);
    }

    return {outVerticesA, outIndicesA, outVerticesB, outIndicesB};
}

void SmoothMeshProcessor::processRightEdge(Chunk* chunkCenter, Chunk* chunkRight) {
    if (!chunkCenter || !chunkRight) return;

    auto& centerMeshData = chunkCenter->meshData;
    auto& rightMeshData = chunkRight->meshData;

    std::vector<MeshVertex>& centerRightEdgeVerts = centerMeshData.rightEdgeVertices;
    std::vector<MeshVertex>& rightLeftEdgeVerts = rightMeshData.leftEdgeVertices;

    const std::vector<unsigned int> centerRightEdgeIndices = centerMeshData.rightEdgeIndices;
    const std::vector<unsigned int> rightLeftEdgeIndices = rightMeshData.leftEdgeIndices;

    auto processedEdges = processEdgePair(centerRightEdgeVerts, centerRightEdgeIndices,
                                          rightLeftEdgeVerts, rightLeftEdgeIndices, welder);

    centerMeshData.rightEdgeVertices = processedEdges.edgeAVertices;
    centerMeshData.rightEdgeIndices = processedEdges.edgeAIndices;
    rightMeshData.leftEdgeVertices = processedEdges.edgeBVertices;
    rightMeshData.leftEdgeIndices = processedEdges.edgeBIndices;
}

void SmoothMeshProcessor::processBottomEdge(Chunk* chunkCenter, Chunk* chunkBottom) {
    if (!chunkCenter || !chunkBottom) return;

    auto& centerMeshData = chunkCenter->meshData;
    auto& bottomMeshData = chunkBottom->meshData;

    std::vector<MeshVertex>& centerBottomEdgeVerts = centerMeshData.bottomEdgeVertices;
    std::vector<MeshVertex>& bottomTopEdgeVerts = bottomMeshData.topEdgeVertices;

    const std::vector<unsigned int> centerBottomEdgeIndices = centerMeshData.bottomEdgeIndices;
    const std::vector<unsigned int> bottomTopEdgeIndices = bottomMeshData.topEdgeIndices;

    auto processedEdges = processEdgePair(centerBottomEdgeVerts, centerBottomEdgeIndices,
                                          bottomTopEdgeVerts, bottomTopEdgeIndices, welder);

    centerMeshData.bottomEdgeVertices = processedEdges.edgeAVertices;
    centerMeshData.bottomEdgeIndices = processedEdges.edgeAIndices;
    bottomMeshData.topEdgeVertices = processedEdges.edgeBVertices;
    bottomMeshData.topEdgeIndices = processedEdges.edgeBIndices;
}

const std::vector<MeshVertex>& SmoothMeshProcessor::getVertices() const {
    return welder.getUniqueVertices();
}

const std::vector<unsigned int>& SmoothMeshProcessor::getIndices() const {
    return indices;
}
