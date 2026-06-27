#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/RenderLayer.hpp"
#include "rendering/Texture.hpp"
#include "rendering/UniformData.hpp"

class ShaderProgram;
class Model;

struct Renderable {
    Model* model;
    GLuint shaderID;
    RenderLayer layer;
    bool shouldRender = false;

    Renderable(Model* model, GLuint shaderID, RenderLayer layer, bool shouldRender = false)
        : model(model), shaderID(shaderID), layer(layer), shouldRender(shouldRender) {}

    Renderable() = default;
};