#pragma once

enum class RenderLayer : uint8_t {
    Skybox,
    Sun,
    Terrain,
    StaticObjects,
    DynamicObjects,
    Weather,
    Projectiles,
};