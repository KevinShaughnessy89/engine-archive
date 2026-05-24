#pragma once
#include "core/PrecompiledHeader.hpp"

#include <GLFW/glfw3.h>

#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "Projectile.hpp"  // Assuming this exists
#include "core/Core.hpp"
#include "core/KeyHandling.hpp"
#include "core/KeyObserver.hpp"
#include "core/MouseObserver.hpp"
#include "physics/ProjectileManagerStructs.hpp"

class ProjectileManager : public MouseObserver, public KeyObserver {
   private:
    // Use descriptive names and appropriate containers
    std::vector<ProjectileAsset> projectileTemplates;  // Templates for creating new projectiles

    // Unified callback system using std::function for flexibility
    std::unordered_map<int, std::function<void()>> keyBindings;

    void onKeyEvent(int key, int scancode, int action, int mods) override;
    void onContinuousInput(double deltaTime, const KeyHandling& keyHandler) override;

    // Configuration
    bool isLoggingEnabled = false;

    // Private helper methods
    void removeExpiredProjectiles();

   public:
    // Constructors
    ProjectileManager() { setDefaultKeyBindings(); }

    std::vector<std::string> availableProjectileTypes = {"cube", "sphere"};
    std::string currentProjectileType = "cube";
    int currentProjectileTypeIndex = 0;

    void switchProjectileType();

    // Delete copy operations to prevent issues with unique_ptr
    ProjectileManager(const ProjectileManager&) = delete;
    ProjectileManager& operator=(const ProjectileManager&) = delete;

    // Move operations are fine
    ProjectileManager(ProjectileManager&&) = default;
    ProjectileManager& operator=(ProjectileManager&&) = default;

    void init();

    // Core projectile management
    void addProjectileAsset(const ProjectileAsset& projectile);
    void fireProjectile();
    void update(float deltaTime);  // Renamed from integrateGlobal for clarity
    void clearAllProjectiles();

    // Callback registration system (improved interface)
    void registerCallback(int key, void (ProjectileManager::*function)());
    void registerFireCallback(int key);
    void setDefaultKeyBindings();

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
