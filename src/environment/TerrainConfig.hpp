#pragma once

struct TerrainConfig {
    inline static constexpr int triangleCount = 32;
    inline static constexpr bool useTriangleStrips = true;
    inline static constexpr int gridSize = 10;
    inline static constexpr int gridResolution = 10;
    inline static int lookUpRadius = gridSize / 2;
};