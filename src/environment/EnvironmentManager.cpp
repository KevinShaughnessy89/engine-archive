#include "EnvironmentManager.hpp"

#include "ChunkManager.hpp"
#include "components/environment/SkyState.hpp"
#include "components/rendering/Renderable.hpp"
#include "components/rendering/SunState.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"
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

    auto& sunRenderable = Registry.emplace<Renderable>(
        sunEntity, sunModel->getModel(), Display.getSunShaderID(), RenderLayer::Sun, true);
    auto& sunState = Registry.emplace<SunState>(sunEntity);

    auto& skyRenderable = Registry.emplace<Renderable>(
        skyboxEntity, skybox->getModel(), Display.getSkyShaderID(), RenderLayer::Skybox, true);
    auto& skyState = Registry.emplace<SkyState>(skyboxEntity);

    auto weatherEntity = Registry.create();
    auto& weatherRenderable = Registry.emplace<InstancedRenderable>(
        weatherEntity, particleSystem->getModel(), Display.getParticleShaderID(),
        RenderLayer::Weather, true);
}

void EnvironmentManager::update(double deltaTime) {
    particleSystem->update(deltaTime);
}

std::vector<entt::entity> EnvironmentManager::getStaticGeometryAtPoint(const glm::vec3 point) {
    return Chunks.getAdjacentGridTriangles(point);
}