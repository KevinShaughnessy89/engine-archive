#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/InstancedMeshVertex.hpp"
#include "rendering/RenderLayer.hpp"
#include "rendering/Texture.hpp"
#include "rendering/UniformData.hpp"

class InstancedModel;

struct InstancedRenderable {
    InstancedModel* model;
    std::vector<InstancedMeshVertex>& bufferData;
    GLuint shaderID;
    RenderLayer layer;
    bool shouldRender = false;

    InstancedRenderable(InstancedModel* model, std::vector<InstancedMeshVertex>& bufferData,
                        GLuint shaderID, RenderLayer layer, bool shouldRender = false)
        : model(model),
          bufferData(bufferData),
          shaderID(shaderID),
          layer(layer),
          shouldRender(shouldRender) {}
};