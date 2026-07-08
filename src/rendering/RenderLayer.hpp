#pragma once

enum class RenderLayer : uint8_t {
    Skybox,
    Sun,
    Terrain,
    Objects,
    InstancedObjects,
    Weather,
    Projectiles,
};