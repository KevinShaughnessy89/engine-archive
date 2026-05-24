#pragma once
#include "core/PrecompiledHeader.hpp"

#include "rendering/ModelUpdateable.hpp"

class Skybox : public ModelUpdateable {
   public:
    Skybox();
    std::vector<UniformData>& updateModelUniforms() override;
    void createModel() override;
    void render(ShaderProgram* shader, int lastFreeTextureID) override;
};
