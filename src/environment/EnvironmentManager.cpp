#define ENABLE_LOGGING

#include "EnvironmentManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "core/Core.hpp"
#include "rendering/ModelUpdateable.hpp"
#include "common/log.hpp"
#include "environment/ParticleSystem.hpp"
#include "rendering/sky/SunModel.hpp"
#include "rendering/sky/SkyGradient.hpp"
#include "rendering/sky/Skybox.hpp"

EnvironmentManager::EnvironmentManager() {
    m_ParticleSystem = new ParticleSystem();
}

EnvironmentManager::~EnvironmentManager() {
    delete m_ParticleSystem;
    m_ParticleSystem = nullptr;
}

void EnvironmentManager::init() {
    createBatches();
}

void EnvironmentManager::createBatches() {
    Display.getBatchRenderer().createBatch("skybox", Display.getSkyShader());
    Display.getBatchRenderer().addGlobalUniforms(
        "skybox",
        std::make_pair(std::string("projection"), glm::mat4(1.0f)),
        std::make_pair(std::string("view"), glm::mat4(1.0f))
    );
    Display.getBatchRenderer().addModelToBatch("skybox", new Skybox);
    Display.getBatchRenderer().addModelToBatch("skybox", new SkyGradient);


    Display.getBatchRenderer().createBatch("sun", Display.getSunShader());
    Display.getBatchRenderer().addModelToBatch("sun", new SunModel);
        Display.getBatchRenderer().addGlobalUniforms(
        "sun",
        std::make_pair(std::string("projection"), glm::mat4(1.0f)),
        std::make_pair(std::string("view"), glm::mat4(1.0f))
    );
}