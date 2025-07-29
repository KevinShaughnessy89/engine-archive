#pragma once
#include <functional>
#include "BatchRendererStructs.hpp"
#include "rendering/Model.hpp"

class ShaderProgram;
class Model;

class ModelUpdateable {
    public:
        Model* model;
        ModelUpdateable() = default;
        bool shouldRender = false;
        std::vector<UniformData> latestUniforms;
        void setModel(Model* model) { this->model = model; };
        virtual void createModel() = 0;
        virtual void render(ShaderProgram* shader, int firstFreeTextureID) { this->model->render(shader, firstFreeTextureID); }
        virtual std::vector<UniformData>& update() = 0;
};