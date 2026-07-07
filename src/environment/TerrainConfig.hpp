#pragma once

#include <cstdint>

struct TerrainConfig {
    inline static constexpr int triangleCount = 32;
    inline static constexpr bool useTriangleStrips = true;
    inline static constexpr int gridSize = 10;
    inline static constexpr int gridResolution = 10;
    inline static int lookUpRadius = gridSize * 4;
    inline static constexpr uint32_t seed = 1337u;
};