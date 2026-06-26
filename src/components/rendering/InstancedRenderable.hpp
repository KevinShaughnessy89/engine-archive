#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/RenderLayer.hpp"
#include "rendering/Texture.hpp"
#include "rendering/UniformData.hpp"


class ShaderProgram;
class Model;

struct InstancedRenderable {
    Model* model;
    GLuint* shaderID;
    RenderLayer layer;
    bool shouldRender = false;
};