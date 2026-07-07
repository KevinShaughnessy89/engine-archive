#include "TriangleManager.hpp"

uint32_t TriangleManager::create(TriangleData data) {
    uint32_t id = static_cast<uint32_t>(triangles.size());
    data.triangleIndex = id;
    triangles.push_back(std::move(data));
    return id;
}

TriangleData& TriangleManager::get(uint32_t triangleId) {
    return triangles[triangleId];
}

const TriangleData& TriangleManager::get(uint32_t triangleId) const {
    return triangles[triangleId];
}
