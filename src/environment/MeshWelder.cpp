#include "MeshWelder.hpp"

#include <glm/geometric.hpp>     // for normalize
#include <glm/gtc/type_ptr.hpp>  // if needed for Vec conversions

#include "rendering/MeshStructs.hpp"

MeshWelder::MeshWelder(float eps) : epsilon(eps) {
}

WeldKey MeshWelder::quantize(const glm::vec3& worldPosition) const {
    return WeldKey{static_cast<int64_t>(std::floor(worldPosition.x / epsilon)),
                   static_cast<int64_t>(std::floor(worldPosition.y / epsilon)),
                   static_cast<int64_t>(std::floor(worldPosition.z / epsilon)), 0, 0};
}

int MeshWelder::addVertex(const MeshVertex& meshVertex) {
    WeldKey newKey = quantize(meshVertex.position);

    auto it = snappedPositions.find(newKey);
    if (it != snappedPositions.end()) {
        int existingIndex = static_cast<int>(it->second);
        MeshVertex& existing = uniqueVertices[existingIndex];

        // Average normals, tangents, bitangents if those exist.
        existing.normal = glm::normalize(existing.normal + meshVertex.normal);
        existing.tangent = glm::normalize(existing.tangent + meshVertex.tangent);
        existing.bitangent = glm::normalize(existing.bitangent + meshVertex.bitangent);
        // Potentially average other attributes if needed.

        return existingIndex;
    }

    // Convert back to world coordinates (snapped)
    glm::vec3 snappedVertex(static_cast<float>(newKey.idx) * epsilon,
                            static_cast<float>(newKey.idy) * epsilon,
                            static_cast<float>(newKey.idz) * epsilon);

    MeshVertex newVertex = meshVertex;  // copy all attributes
    newVertex.position = snappedVertex;

    int newIndex = static_cast<int>(uniqueVertices.size());
    snappedPositions.try_emplace(newKey, static_cast<unsigned int>(newIndex));
    uniqueVertices.emplace_back(std::move(newVertex));
    return newIndex;
}

void MeshWelder::processMesh(const std::vector<MeshVertex>& inputVertices,
                             const std::vector<int>& inputIndices) {
    clear();
    lastVertexRemap.clear();
    lastVertexRemap.resize(inputVertices.size());

    // First, weld vertices and record their mapping.
    for (size_t i = 0; i < inputVertices.size(); ++i) {
        lastVertexRemap[i] = addVertex(inputVertices[i]);
    }

    // Remap indices
    outputIndices.clear();
    outputIndices.reserve(inputIndices.size());
    for (int oldIndex : inputIndices) {
        if (oldIndex >= 0 && static_cast<size_t>(oldIndex) < lastVertexRemap.size()) {
            outputIndices.push_back(static_cast<unsigned int>(lastVertexRemap[oldIndex]));
        }
    }
}

void MeshWelder::clear() {
    snappedPositions.clear();
    uniqueVertices.clear();
    outputIndices.clear();
    lastVertexRemap.clear();
}

const std::vector<MeshVertex>& MeshWelder::getUniqueVertices() const {
    return uniqueVertices;
}

const std::vector<unsigned int>& MeshWelder::getIndices() const {
    return outputIndices;
}

const std::vector<int>& MeshWelder::getLastVertexRemap() const {
    return lastVertexRemap;
}
