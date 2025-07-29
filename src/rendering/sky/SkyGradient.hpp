#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/ModelUpdateable.hpp"
#include "rendering/BatchRendererStructs.hpp"
#include "SunHelper.hpp"

class Model;
class ShaderProgram;

class SkyGradient : public ModelUpdateable {

    public:

        SkyGradient() {
            createModel();
        }

        Model* model = nullptr;

        float elevation = 0.0f;
        float azimuth = 0.f;
        float currentTime = 0.f;
        float size = 10.0f;
        float intensity = 100.0f;

        glm::vec3 sunDirection = glm::vec3(0.0f);
        glm::vec3 sunPosition = glm::vec3(0.0f);
        glm::vec3 colour = glm::vec3(0.0f);
        glm::vec3 top, horizon, bottom;

        void createModel() override {}
        std::vector<UniformData>& update() override;
    
};
