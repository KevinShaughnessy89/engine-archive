#pragma once

#include <cstdint>

struct TerrainConfig {
    inline static constexpr int triangleCount = 32;
    inline static constexpr bool useTriangleStrips = true;
    inline static constexpr int gridSize = 32;
    inline static constexpr int gridResolution = gridSize;
    inline static int lookUpRadius = 8;
    inline static constexpr uint32_t seed = 1337u;
    inline static constexpr int renderRadius = 16;
};