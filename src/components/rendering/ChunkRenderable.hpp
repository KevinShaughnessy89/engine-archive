#pragma once
#include "rendering/RenderLayer.hpp"

class ChunkModel;

struct ChunkRenderable {
    ChunkModel* model = nullptr;
    GLuint shaderID = std::numeric_limits<int>::max();
    RenderLayer layer = RenderLayer::Objects;
    bool shouldRender = false;

    ChunkRenderable(ChunkModel* model, GLuint shaderID, RenderLayer layer,
                    bool shouldRender = false)
        : model(model), shaderID(shaderID), layer(layer), shouldRender(shouldRender) {}
};