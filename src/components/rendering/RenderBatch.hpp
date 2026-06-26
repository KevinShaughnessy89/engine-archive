#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/RenderLayer.hpp"
#include "rendering/BatchRendererStructs.hpp"

class ShaderProgram;
class Model;

struct RenderBatch {
    RenderLayer layer;`
    std::vector<UniformData> uniforms;
};