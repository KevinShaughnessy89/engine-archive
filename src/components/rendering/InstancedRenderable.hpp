#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/RenderLayer.hpp"

class InstancedModel;

struct InstancedRenderable {
    InstancedModel* model;
    GLuint shaderID;
    RenderLayer layer;
    bool shouldRender = false;

    InstancedRenderable() = default;
    InstancedRenderable(InstancedModel* model, GLuint shaderID, RenderLayer layer,
                        bool shouldRender)
        : model(model), shaderID(shaderID), layer(layer), shouldRender(shouldRender) {}
};