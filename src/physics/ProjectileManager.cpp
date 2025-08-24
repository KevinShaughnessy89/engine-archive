#include "ProjectileManager.hpp"

#include "collision/shapes/Ray.hpp"
#include "core/Core.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/LightSource.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"

void ProjectileManager::init() {
    Display.getBatchRenderer().createBatch("projectiles", Display.getShader("model"));
}

void ProjectileManager::addProjectileAsset(const ProjectileAsset& projectile) {
    projectileTemplates.push_back(projectile);
}

void ProjectileManager::fireProjectile(const std::string& bulletType) {
    // Use range-based for loop and const reference
    for (const auto& projectileType : projectileTemplates) {
        std::cout << "Checking projectile type: " << projectileType.UID << std::endl;
        if (projectileType.UID == bulletType) {
            // Use smart pointer for automatic memory management

            const auto cameraPos = Camera.getCameraPosition();
            const auto cameraForward = Camera.getCameraForward();
            glm::vec3 velocity = cameraForward * projectileType.force;
            glm::vec3 acceleration = glm::vec3(0.f);

            auto newProjectile = std::make_shared<Projectile>(
                projectileType.UID, projectileType.filepath, cameraPos, velocity, acceleration,
                projectileType.inverseMass, projectileType.force);

            // Optional: Add logging level check to avoid unnecessary string operations
            if (isLoggingEnabled) {
                std::cout << "Projectile fired - Position: " << glm::to_string(cameraPos)
                          << ", Direction: " << glm::to_string(cameraForward) << std::endl;
            }
            Display.getBatchRenderer().addModelToBatch("projectiles", newProjectile.get());

            activeProjectiles.push_back(newProjectile);

            return;  // Exit early once we find the matching projectile type
        }
    }

    // Log warning if projectile type not found
    std::cerr << "Warning: Projectile type '" << bulletType << "' not found!" << std::endl;
}

void ProjectileManager::update(float deltaTime) {
    if (deltaTime <= 0.0f) return;  // Guard against invalid delta time

    // Update all projectiles
    for (auto& projectile : activeProjectiles) {
        projectile->integrate(deltaTime);
        projectile->currentLifetime += deltaTime;
    }

    // Remove expired projectiles
    removeExpiredProjectiles();
}

void ProjectileManager::removeExpiredProjectiles() {
    auto removeCondition = [this](const std::shared_ptr<Projectile>& projectile) {
        const bool expired = projectile->currentLifetime >= projectile->maxLifetime;
        if (expired && isLoggingEnabled) {
            std::cout << "Projectile expired - Lifetime: " << projectile->currentLifetime
                      << std::endl;
            // Remove from the batch renderer
            Display.getBatchRenderer().removeModelFromBatch("projectiles", projectile.get());
        }
        return expired;  // std::remove_if needs a bool return
    };

    activeProjectiles.erase(
        std::remove_if(activeProjectiles.begin(), activeProjectiles.end(), removeCondition),
        activeProjectiles.end());  // shared_ptr deletes automatically
}

void ProjectileManager::clearAllProjectiles() {
    activeProjectiles.clear();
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

void ProjectileManager::registerFireCallback(int key, const std::string& bulletType) {
    keyBindings.emplace(key, [this, bulletType]() { this->fireProjectile(bulletType); });
}

void ProjectileManager::setDefaultKeyBindings(const std::string& defaultBulletType) {
    registerFireCallback(GLFW_MOUSE_BUTTON_LEFT, defaultBulletType);

    // Example of additional bindings you might want
    registerCallback(GLFW_KEY_R, &ProjectileManager::clearAllProjectiles);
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
    return activeProjectiles.size();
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