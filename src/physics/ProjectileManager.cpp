#include "ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"


ProjectileManager::ProjectileManager() {
    setProjectileKeyBindings("bullet1");
}
void ProjectileManager::addProjectile(Projectile projectile) {
    Projectiles.push_back(projectile);
}

void ProjectileManager::fireProjectile(std::string bulletType) {
    for (auto i = Projectiles.begin(); i != Projectiles.end(); i++) {
        if (i->UID.compare(bulletType) == 0) {
            Projectile projectile(*i);
            projectile.setMotion(CameraManager.getPosition(), CameraManager.getCameraForward());
            std::cout << "projectile position: " << glm::to_string(CameraManager.getCameraForward()) << " direction: " << glm::to_string(CameraManager.getCameraForward()) << std::endl;
            ProjectileRegistry.push_back(projectile);
        }
    }
}

void ProjectileManager::integrateGlobal(float duration) {
    for (auto i = ProjectileRegistry.begin(); i != ProjectileRegistry.end(); i++) {
        i->integrate(duration);
    }
}

void ProjectileManager::drawProjectiles(ShaderProgram* shader) {
    for (auto i = ProjectileRegistry.begin(); i != ProjectileRegistry.end(); i++) {
        if (i->objectModel != NULL) i->Draw(*shader);
    }
}

void ProjectileManager::clearResource(std::vector<Projectile>::iterator p) {
        ProjectileRegistry.erase(p);
}

int mouseButtonCodesToCheck[] = { GLFW_MOUSE_BUTTON_LEFT };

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

void ProjectileManager::pollMouseEvents() {
    for ( int buttonCode : mouseButtonCodesToCheck ) {
        if (mouseButtonState[buttonCode].isPressed && !mouseButtonState[buttonCode].isReleased) {
            auto iter = projectileKeyBindings.find(buttonCode);
            iter->second();
        }
    }
}