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
    auto skyboxEntity = Registry.create();
    auto sunEntity = Registry.create();

    this->skybox = std::make_unique<Skybox>();
    this->sunModel = std::make_unique<SunModel>();

    auto&& [sunRenderable, sunState] = Registry.emplace<Renderable, SunState>(
        sunEntity, sunModel.get(), Display.getSunShader(), RenderLayer::Sun, true);
    auto& [skyRenderable, skyState] = Registry.emplace<Renderable, SkyState>(
        skyboxEntity, skybox.get(), Display.getSkyShader(), RenderLayer::Skybox, true);

    auto weatherEntity = Registry.create();
    auto& weatherRenderable = Registry.emplace<Renderable>(
        weatherEntity, particleSystem, Display.getParticleShader(), RenderLayer::Weather, true);
}

void EnvironmentManager::update(double deltaTime) {
    particleSystem->update(deltaTime);
}

std::vector<entt::entity> getStaticGeometryAtPoint(glm::vec3 point) {
    return Chunks.getAdjacentGridTriangles(point);
}
