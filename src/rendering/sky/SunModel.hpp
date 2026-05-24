#pragma once
#include "core/PrecompiledHeader.hpp"

#include "SunHelper.hpp"

#include "rendering/ModelUpdateable.hpp"

class ShaderProgram;

class SunModel : public ModelUpdateable {
   public:
    SunModel();
    ~SunModel();

    void createModel() override;
    void render(ShaderProgram* shader, int lastFreeTextureID) override;
    std::vector<UniformData>& updateModelUniforms();

   private:
    glm::vec3 sunPosition = glm::vec3(0.0f);
    glm::vec3 sunColour = glm::vec3(0.0f);
    glm::vec3 sunDirection = glm::vec3(0.0f);
};
