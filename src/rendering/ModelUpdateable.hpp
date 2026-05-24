#pragma once
#include "core/PrecompiledHeader.hpp"
#include <functional>

#include "BatchRendererStructs.hpp"
#include "rendering/Model.hpp"

class ShaderProgram;
class Model;

class ModelUpdateable {
   public:
    Model* model;
    ModelUpdateable() = default;
    bool shouldRender = true;
    std::vector<UniformData> latestUniforms;
    void setModel(Model* model) { this->model = model; };
    virtual void createModel() = 0;
    virtual void render(ShaderProgram* shader, int firstFreeTextureID) {
        this->model->render(shader, firstFreeTextureID);
    }
    virtual std::vector<UniformData>& updateModelUniforms() = 0;
};
