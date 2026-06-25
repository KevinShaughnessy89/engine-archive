#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/Texture.hpp"
#include "rendering/RenderLayer.hpp"
#include "rendering/BatchRendererStructs.hpp"

class ShaderProgram;
class Model;

struct InstancedRenderable {
    Model* model;
    ShaderProgram* shader;
    RenderLayer layer;
    std::vector<UniformData> uniforms;
    bool shouldRender = false;
};