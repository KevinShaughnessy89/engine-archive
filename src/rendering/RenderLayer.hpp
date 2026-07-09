#pragma once

#include "core/PrecompiledHeader.hpp"

enum class RenderLayer : uint8_t {
    Skybox,
    Sun,
    Terrain,
    Objects,
    InstancedObjects,
    Weather,
    Projectiles,
};

inline RenderLayer renderLayerFromString(const std::string& typeStr) {
    if (typeStr == "Skybox") return RenderLayer::Skybox;
    if (typeStr == "Sun") return RenderLayer::Sun;
    if (typeStr == "Terrain") return RenderLayer::Terrain;
    if (typeStr == "Objects") return RenderLayer::Objects;
    if (typeStr == "InstancedObjects") return RenderLayer::InstancedObjects;
    if (typeStr == "Weather") return RenderLayer::Weather;
    if (typeStr == "Projectiles") return RenderLayer::Projectiles;

    std::cout << "Cannot find render layer " << typeStr << std::endl;
    return RenderLayer::Objects;
}