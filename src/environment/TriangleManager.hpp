#pragma once

#include "components/collision/ShapeData.hpp"
#include "core/PrecompiledHeader.hpp"

// Owns TriangleData for every terrain triangle in the world, addressable by the uint32_t id
// handed out on creation - the equivalent of entt::registry for triangles, which are no
// longer backed by entities.
// create() is only ever called from the main thread (chunk streaming, Game::updateWorld),
// same as entt::registry::create() is today. get() is called from the FixedRateClock
// collision thread while create() may be growing the backing vector concurrently from chunk
// streaming - this mirrors the same not-fully-synchronized create-vs-read pattern the
// entt::entity-backed triangles already had against Registry.
class TriangleManager {
   public:
    TriangleManager() = default;

    uint32_t create(TriangleData data);

    TriangleData& get(uint32_t triangleId);
    const TriangleData& get(uint32_t triangleId) const;

   private:
    std::vector<TriangleData> triangles;
};
