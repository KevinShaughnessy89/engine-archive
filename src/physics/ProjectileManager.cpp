#include "ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/CameraManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/LightSource.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "/home/kevinshaughnessy89/engine/src/Core.h"

void ProjectileManager::addProjectile(Projectile projectile) {
    projectiles.push_back(projectile);
}

void ProjectileManager::fireProjectile(std::string bulletType) {
    for (const auto projectileType : projectiles) {
        if (projectileType.UID.compare(bulletType) == 0) {
            Projectile* newProjectile = new Projectile(projectileType);
            newProjectile->setMotion(Camera.getCameraPosition(), Camera.getCameraForward());
            std::cout << "projectile position: " << glm::to_string(Camera.getCameraPosition()) << " direction: " << glm::to_string(Camera.getCameraForward()) << std::endl;
            projectileRegistry.push_back(newProjectile);
        }
    }
}

void ProjectileManager::integrateGlobal(float duration) {
    for (const auto projectile : projectileRegistry) {
        projectile->integrate(duration);
        std::cout << "duration: " << duration << std::endl;
        projectile->currentLifetime += duration;
        std::cout << "current lifetime: " << projectile->currentLifetime << std::endl;
        checkLifetimes();
    }
}

void ProjectileManager::checkLifetimes() {
    for (auto i = projectileRegistry.begin(); i != projectileRegistry.end();) {
        if ((*i)->currentLifetime >= (*i)->maxLifetime) {
            std::cout << "erased with duration: " << (*i)->currentLifetime << std::endl;
            i = projectileRegistry.erase(i);
        } else {
            ++i;
        }
    }
}

void ProjectileManager::drawProjectiles(ShaderProgram* shader) {
    shader->use();
    for (const auto& projectile : projectileRegistry) {
        if (projectile->objectModel != NULL) {
            projectile->objectModel->Draw(*shader, AssetType::Mesh);
        }
    }
}

std::vector<Projectile*>::iterator ProjectileManager::clearResource(std::vector<Projectile*>::iterator p) {
        return projectileRegistry.erase(p);
}

// have to assign pointer values at runtime, thus the lambda
void ProjectileManager::insertCallbackFunction(int key, void(ProjectileManager::*function)()) { // member function pointer
    projectileKeyBindings.emplace(key, [this, function]() {(this->*function)(); }); // lambda function references runtime object through this pointer
}

void ProjectileManager::insertCallbackFunctionStr(int key, std::string str, void(ProjectileManager::*function)(std::string)) { // member function pointer
    projectileKeyBindings.emplace(key, [this, function, str]() {(this->*function)(str); }); // lambda function references runtime object through this pointer
}

void ProjectileManager::setProjectileKeyBindings(std::string bulletType) {
  insertCallbackFunctionStr(GLFW_MOUSE_BUTTON_LEFT, bulletType, &ProjectileManager::fireProjectile);
}

void ProjectileManager::mouseButtonEvent(int button, int action, int mods) {
    projectileKeyBindings[button]();
}