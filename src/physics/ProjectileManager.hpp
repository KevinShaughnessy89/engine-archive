#pragma once

#include <GLFW/glfw3.h>

#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "Projectile.hpp"  // Assuming this exists
#include "core/MouseObserver.hpp"
#include "physics/ProjectileManagerStructs.hpp"

class ProjectileManager : public MouseObserver {
   private:
    // Use descriptive names and appropriate containers
    std::vector<ProjectileAsset> projectileTemplates;  // Templates for creating new projectiles

    // Unified callback system using std::function for flexibility
    std::unordered_map<int, std::function<void()>> keyBindings;

    // Configuration
    bool isLoggingEnabled = false;

    // Private helper methods
    void removeExpiredProjectiles();

   public:
    // Constructors
    ProjectileManager() { setDefaultKeyBindings("cube"); }

    // Delete copy operations to prevent issues with unique_ptr
    ProjectileManager(const ProjectileManager&) = delete;
    ProjectileManager& operator=(const ProjectileManager&) = delete;

    // Move operations are fine
    ProjectileManager(ProjectileManager&&) = default;
    ProjectileManager& operator=(ProjectileManager&&) = default;

    void init();

    // Core projectile management
    void addProjectileAsset(const ProjectileAsset& projectile);
    void fireProjectile(const std::string& bulletType);
    void update(float deltaTime);  // Renamed from integrateGlobal for clarity
    void clearAllProjectiles();

    // Callback registration system (improved interface)
    void registerCallback(int key, void (ProjectileManager::*function)());
    void registerFireCallback(int key, const std::string& bulletType);
    void setDefaultKeyBindings(const std::string& defaultBulletType);

    // Template version for more complex callbacks (optional advanced usage)
    template <typename... Args>
    void registerCallback(int key, void (ProjectileManager::*function)(Args...), Args... args);

    // Input handling
    void mouseButtonEvent(int button, int action, int mods) override;
    std::vector<std::shared_ptr<Projectile>> activeProjectiles;  // Currently active projectiles

    // Utility methods
    size_t getActiveProjectileCount() const;
    void setLogging(bool enabled);
    std::vector<std::string> getAvailableProjectileTypes() const;
};