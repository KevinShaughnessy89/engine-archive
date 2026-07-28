#pragma once

#include "core/PrecompiledHeader.hpp"

enum class ShaderType {
    Model,
    AnimatedModel,
    Light,
    Terrain,
    Sky,
    Particle,
    Blur,
    Combine,
    Sun,
    NormalMap,
    ShadowDepth,
    InstancedShadowDepth,
    InstancedModel,
    ImposterModel
};

inline ShaderType shaderTypeFromString(const std::string& typeStr) {
    if (typeStr == "model") return ShaderType::Model;
    if (typeStr == "animatedModel") return ShaderType::AnimatedModel;
    if (typeStr == "light") return ShaderType::Light;
    if (typeStr == "terrain") return ShaderType::Terrain;
    if (typeStr == "sky") return ShaderType::Sky;
    if (typeStr == "particle") return ShaderType::Particle;
    if (typeStr == "blur") return ShaderType::Blur;
    if (typeStr == "combine") return ShaderType::Combine;
    if (typeStr == "sun") return ShaderType::Sun;
    if (typeStr == "normalMap") return ShaderType::NormalMap;
    if (typeStr == "shadowDepth") return ShaderType::ShadowDepth;
    if (typeStr == "instancedModel") return ShaderType::InstancedModel;
    if (typeStr == "imposterModel") return ShaderType::ImposterModel;

    std::cout << "Cannot find shader " << typeStr << std::endl;
    return ShaderType::Model;
}
