#include "ProjectileManager.hpp"

#include "collision/CollisionType.hpp"
#include "collision/shapes/ColliderFactory.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "components/physics/PhysicsComponents.hpp"
#include "components/rendering/CameraState.hpp"
#include "components/rendering/Renderable.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "rendering/CameraManagerStructs.hpp"
#include "rendering/Model.hpp"
#include "rendering/RenderLayer.hpp"

void ProjectileManager::init() {
}

void ProjectileManager::addProjectileAsset(const ProjectileAsset& projectile) {
    projectileTemplates.push_back(projectile);
}

void ProjectileManager::fireProjectile() {
    for (const auto& projectileType : projectileTemplates)
        if (projectileType.UID == currentProjectileType) {
            auto view = Registry.view<CameraState>();
            auto& cameraEntity = *view.begin();
            CameraState cameraState = view.get<CameraState>(cameraEntity);

            const auto cameraPos = cameraState.cameraPosition;
            const auto cameraForward = cameraState.cameraForward;
            glm::vec3 velocity = cameraForward * projectileType.force;
            glm::vec3 acceleration = glm::vec3(0.f);

            if (isLoggingEnabled) {
                std::cout << "Projectile fired - Position: " << glm::to_string(cameraPos)
                          << ", Direction: " << glm::to_string(cameraForward) << std::endl;
            }

            entt::entity e = Registry.create();

            auto model = std::make_unique<Model>(projectileType.filepath);

            Registry.emplace<Position>(e, cameraPos);
            Registry.emplace<Velocity>(e, velocity, glm::vec3(0.0f));
            Registry.emplace<Acceleration>(e, acceleration);
            Registry.emplace<InverseMass>(e, projectileType.inverseMass);
            Registry.emplace<Renderable>(e, model.get(), RenderLayer::Projectiles, true);
            Registry.emplace<Force>(e, projectileType.force);

            switch (projectileType.boundingVolume) {
                case CollisionType::Sphere: {
                    SphereData& data = ColliderFactory::addSphere(Registry, e);
                    Sphere::defineBoundingVolume(data, model->calculateGeometricData());
                    break;
                }
                case CollisionType::OBB: {
                    OBBData& data = ColliderFactory::addOBB(Registry, e);
                    OBB::defineBoundingVolume(data, model->calculateGeometricData());
                    break;
                }
            }

            projectileEntityRegistry.push_back(e);
        }
}

void ProjectileManager::switchProjectileType() {
    static int currentIndex = 0;
    int newIndex = ++currentIndex % availableProjectileTypes.size();
    currentProjectileType = availableProjectileTypes[newIndex];
    currentProjectileTypeIndex = newIndex;
    std::cout << "Switched to projectile type: " << currentProjectileType << std::endl;
}

void ProjectileManager::removeExpiredProjectiles() {
}

void ProjectileManager::clearAllProjectiles() {
}

// Template-based callback registration for better type safety
template <typename... Args>
void ProjectileManager::registerCallback(int key, void (ProjectileManager::*function)(Args...),
                                         Args... args) {
    keyBindings.emplace(key, [this, function, args...]() { (this->*function)(args...); });
}

// Specialized versions for common use cases
void ProjectileManager::registerCallback(int key, void (ProjectileManager::*function)()) {
    keyBindings.emplace(key, [this, function]() { (this->*function)(); });
}

void ProjectileManager::registerFireCallback(int key) {
    keyBindings.emplace(key, [this]() { this->fireProjectile(); });
}

void ProjectileManager::setDefaultKeyBindings() {
    registerFireCallback(GLFW_MOUSE_BUTTON_LEFT);

    // Example of additional bindings you might want
    registerCallback(GLFW_KEY_Q, &ProjectileManager::switchProjectileType);
}

void ProjectileManager::mouseButtonEvent(int button, int action, int mods) {
    // Only trigger on press events, not release
    if (action != GLFW_PRESS) return;

    auto it = keyBindings.find(button);
    if (it != keyBindings.end()) {
        it->second();  // Execute the callback
    } else if (isLoggingEnabled) {
        std::cout << "No callback registered for mouse button: " << button << std::endl;
    }
}

// Utility methods for better debugging and management
size_t ProjectileManager::getActiveProjectileCount() const {
}

void ProjectileManager::setLogging(bool enabled) {
    isLoggingEnabled = enabled;
}

std::vector<std::string> ProjectileManager::getAvailableProjectileTypes() const {
    std::vector<std::string> types;
    types.reserve(projectileTemplates.size());

    for (const auto& projectile : projectileTemplates) {
        types.push_back(projectile.UID);
    }

    return types;
}

void ProjectileManager::onKeyEvent(int key, int scancode, int action, int mods) {
    if (action != GLFW_PRESS) return;

    auto it = keyBindings.find(key);
    if (it != keyBindings.end()) {
        it->second();  // Execute the callback
    } else if (isLoggingEnabled) {
        std::cout << "No callback registered for key: " << key << std::endl;
    }
}

void ProjectileManager::onContinuousInput(double deltaTime, const KeyHandling& keyHandler) {
}
