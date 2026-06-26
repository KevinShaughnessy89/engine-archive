#include "core/PrecompiledHeader.hpp"
#include "ProjectileManager.hpp"
#include "core/Core.hpp"
#include "rendering/Model.hpp"
#include "collision/shapes/Sphere.hpp"
#include "components/physics/Position.hpp"
#include "components/physics/Velocity.hpp"
#include "components/physics/InverseMass.hpp"
#include "components/physics/Acceleration.hpp"
#include "components/physics/Force.hpp"
#include "components/rendering/Renderable.hpp"
#include "components/collision/Collider.hpp"
#include "collision/shapes/ColliderFactory.hpp"
#include "rendering/Camera.hpp"
#include "collision/CollisionType.hpp"

void ProjectileManager::init() {

}

void ProjectileManager::addProjectileAsset(const ProjectileAsset& projectile) {
    projectileTemplates.push_back(projectile);
}

void ProjectileManager::fireProjectile() {
    for (const auto& projectileType : projectileTemplates)
        if (projectileType.UID == currentProjectileType) {
            const auto cameraPos = Camera.getCameraPosition();
            const auto cameraForward = Camera.getCameraForward();
            glm::vec3 velocity = cameraForward * projectileType.force;
            glm::vec3 acceleration = glm::vec3(0.f);

            if (isLoggingEnabled) {
                std::cout << "Projectile fired - Position: " << glm::to_string(cameraPos)
                          << ", Direction: " << glm::to_string(cameraForward) << std::endl;
            }
 
            entt::entity e = Registry.create();

            auto model = std::make_unique<Model>(projectileType.filepath);

            Registry.emplace<Position>(e, cameraPos);
            Registry.emplace<Velocity>(e,
                velocity, 
                glm::vec3(0.0f)
            );
            Registry.emplace<Acceleration>(e, acceleration);
            Registry.emplace<InverseMass>(e, projectileType.inverseMass);
            Registry.emplace<Renderable>(e, model);
            Registry.emplace<Force>(e, projectileType.force);

            switch(projectileType.boundingVolume) {
                case CollisionType::Sphere:
                    SphereData& data = ColliderFactory::addSphere(Registry, e);
                    Sphere::defineBoundingVolume(data, model->calculateGeometricData())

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
