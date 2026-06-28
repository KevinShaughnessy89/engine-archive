#include "core/PrecompiledHeader.hpp"
#define ENABLE_LOGGING

#include "ChunkManager.hpp"
#include "EnvironmentManager.hpp"
#include "common/log.hpp"
#include "components/environment/SkyState.hpp"
#include "components/rendering/Renderable.hpp"
#include "components/rendering/SunState.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/ParticleSystem.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/sky/Skybox.hpp"
#include "rendering/sky/SunModel.hpp"

EnvironmentManager::EnvironmentManager() {
}

EnvironmentManager::~EnvironmentManager() {
}

void EnvironmentManager::init() {
    particleSystem = new ParticleSystem();
    auto particleEntity = Registry.create();
    auto skyboxEntity = Registry.create();
    auto sunEntity = Registry.create();

    this->skybox = std::make_unique<Skybox>();
    this->sunModel = std::make_unique<SunModel>();
    std::unique_ptr<Model> particleModelPtr = particleSystem->createModel();

    auto& sunRenderable = Registry.emplace<Renderable>(
        sunEntity, sunModel.get(), Display.getSunShaderID(), RenderLayer::Sun, true);
    auto& sunState = Registry.emplace<SunState>(sunEntity);

    auto& skyRenderable = Registry.emplace<Renderable>(
        skyboxEntity, skybox.get(), Display.getSkyShaderID(), RenderLayer::Skybox, true);

    auto& skyState = Registry.emplace<SkyState>(skyboxEntity);

    auto weatherEntity = Registry.create();
    auto& weatherRenderable = Registry.emplace<InstancedRenderable>(
        weatherEntity, particleModelPtr.get(), particleModelPtr->bufferData,
        Display.getParticleShaderID(), RenderLayer::Weather, true);
}

void EnvironmentManager::update(double deltaTime) {
    particleSystem->update(deltaTime);
}

std::vector<entt::entity> getStaticGeometryAtPoint(glm::vec3 point) {
    return Chunks.getAdjacentGridTriangles(point);
}