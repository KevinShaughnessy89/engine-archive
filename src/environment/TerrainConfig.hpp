#pragma once

#include <cstdint>

struct TerrainConfig {
    inline static constexpr int triangleCount = 128;
    inline static constexpr bool useTriangleStrips = true;
    inline static constexpr int gridSize = 256;
    inline static constexpr int gridResolution = 2;
    inline static int lookUpRadius = 2;
    inline static constexpr uint32_t seed = 1337u;
    inline static constexpr int renderRadius = 16;
};