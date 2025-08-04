#include "MeshWelder.hpp"

#include <glm/geometric.hpp>     // for normalize
#include <glm/gtc/type_ptr.hpp>  // if needed for Vec conversions

#include "rendering/MeshStructs.hpp"

MeshWelder::MeshWelder(float eps) : epsilon(eps) {
}

WeldKey MeshWelder::quantize(const glm::vec4& worldPosition) const {
    return WeldKey{static_cast<int64_t>(std::floor(worldPosition.x / epsilon)),
                   static_cast<int64_t>(std::floor(worldPosition.y / epsilon)),
                   static_cast<int64_t>(std::floor(worldPosition.z / epsilon)), 0, 0};
}

int MeshWelder::addVertex(const MeshVertex& meshVertex) {
    std::lock_guard<std::mutex> lock(
        welderMutex);  // Many threads will contend for this, may become a bottleneck

    WeldKey newKey = quantize(meshVertex.position);

    auto it = snappedPositions.find(newKey);
    if (it != snappedPositions.end()) {
        int existingIndex = static_cast<int>(it->second);

        return existingIndex;
    }

    // Convert back to world coordinates (snapped)
    glm::vec4 snappedVertex(static_cast<float>(newKey.idx) * epsilon,
                            static_cast<float>(newKey.idy) * epsilon,
                            static_cast<float>(newKey.idz) * epsilon, 1.f);

    MeshVertex newVertex = meshVertex;  // copy all attributes
    newVertex.position = snappedVertex;

    int newIndex = static_cast<int>(uniqueVertices.size());
    snappedPositions.try_emplace(newKey, static_cast<unsigned int>(newIndex));
    uniqueVertices.emplace_back(newVertex);
    return newIndex;
}

MeshVertex MeshWelder::getVertex(const int index) {
    std::lock_guard<std::mutex> lock(welderMutex);
    if (index > uniqueVertices.size()) {
        std::cerr << "Attempting to access out of bounds unique vertex." << std::endl;
        return MeshVertex();
    }

    return uniqueVertices[index];
}

void MeshWelder::clear() {
    snappedPositions.clear();
    uniqueVertices.clear();
    outputIndices.clear();
}

const std::vector<MeshVertex>& MeshWelder::getUniqueVertices() const {
    return uniqueVertices;
}

const std::vector<unsigned int>& MeshWelder::getIndices() const {
    return outputIndices;
}
