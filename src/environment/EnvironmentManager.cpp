#include "core/PrecompiledHeader.hpp"
#define ENABLE_LOGGING

#include "ChunkManager.hpp"
#include "EnvironmentManager.hpp"
#include "common/log.hpp"
#include "components/rendering/Renderable.hpp"
#include "components/rendering/SkyState.hpp"
#include "components/rendering/SunState.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/ParticleSystem.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/sky/SkyGradient.hpp"
#include "rendering/sky/Skybox.hpp"
#include "rendering/sky/SunModel.hpp"

EnvironmentManager::EnvironmentManager() {
}

EnvironmentManager::~EnvironmentManager() {
}

void EnvironmentManager::init() {
    particleSystem = new ParticleSystem();
    auto skyboxEntity = Registry.create();
    auto sunEntity = Registry.create();

    auto& [sunRenderable, sunState] = Registry.emplace<Renderable, SunState>(sunEntity);
    auto& [skyRenderable, skyState] = Registry.emplace<Renderable, SkyState>(sunEntity);

    this->skybox = std::make_unique<Skybox>();
    this->sunModel = std::make_unique<SunModel>();
    this->skyGradient = std::make_unique<SkyGradient>();
}

void EnvironmentManager::update(double deltaTime) {
    particleSystem->update(deltaTime);
}

void EnvironmentManager::createBatches() {
    Display.getBatchRenderer().createBatch("skybox", Display.getSkyShader());
    Display.getBatchRenderer().addGlobalUniforms(
        "skybox", std::make_pair(std::string("projection"), glm::mat4(1.0f)),
        std::make_pair(std::string("view"), glm::mat4(1.0f)));
    Display.getBatchRenderer().addModelToBatch("skybox", new Skybox);
    Display.getBatchRenderer().addModelToBatch("skybox", new SkyGradient);

    Display.getBatchRenderer().createBatch("sun", Display.getSunShader());
    Display.getBatchRenderer().addModelToBatch("sun", new SunModel);
    Display.getBatchRenderer().addGlobalUniforms(
        "sun", std::make_pair(std::string("projection"), glm::mat4(1.0f)),
        std::make_pair(std::string("view"), glm::mat4(1.0f)));

    particleSystem->shouldRender = true;
    Display.getBatchRenderer().createBatch("weather", Display.getParticleShader());
    Display.getBatchRenderer().addModelToBatch("weather", particleSystem);
    Display.getBatchRenderer().addGlobalUniforms(
        "weather", std::make_pair(std::string("projection"), glm::mat4(1.0f)),
        std::make_pair(std::string("viewPos"), glm::vec3(0.f)),
        std::make_pair(std::string("view"), glm::mat4(1.0f)));
}

std::vector<entt::entity> getStaticGeometryAtPoint(glm::vec3 point) {
    return Chunks.getAdjacentGridTriangles(point);
}
