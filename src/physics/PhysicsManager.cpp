#include "core/PrecompiledHeader.hpp"
#include "PhysicsManager.hpp"

#include "DynamicObject.hpp"
#include "GravityForceGenerator.hpp"
#include "PhysicsObject.hpp"
#include "ProjectileForceGenerator.hpp"
#include "StaticObject.hpp"
#include "ai/Enemy.hpp"
#include "ai/EnemyManager.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "core/Core.hpp"
#include "physics/ProjectileManager.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"

void PhysicsManager::applyGravity() {
    for (auto& object : dynamicObjectRegistry) {
        objectForceRegistry.applyForceOnObject(object.get(), &Gravity);
    }

    for (auto& projectile : Projectiles.activeProjectiles) {
        objectForceRegistry.applyForceOnObject(projectile.get(), &Gravity);
    }
    }
}

void PhysicsManager::applyProjectileForce(glm::vec3 position, glm::vec3 direction, float force,
                                          std::shared_ptr<DynamicObject> object) {
    ProjectileForceGenerator* pf = new ProjectileForceGenerator(position, direction, force);
    objectForceRegistry.applyForceOnObject(object.get(), pf);
}

void PhysicsManager::printObjectLibrary() {
    for (auto i = dynamicObjectRegistry.begin(); i != dynamicObjectRegistry.end(); i++) {
        std::cout << "PhysicsManager object library, object: " << (*i)->UID << std::endl;
    }
}

void PhysicsManager::addDynamicObject(std::shared_ptr<DynamicObject> object) {
    dynamicObjectRegistry.push_back(object);
}

void PhysicsManager::addStaticObject(std::shared_ptr<StaticObject> object) {
    staticObjectRegistry.push_back(object);
}

void PhysicsManager::integrateGlobal(float duration) {
    for (auto& object : dynamicObjectRegistry) {
        object->update(duration);
    }

    for (auto& enemy : Enemies.enemies) {
        enemy->update(duration);
    }

    Projectiles.update(duration);
}

void PhysicsManager::applyForceOnObject(std::shared_ptr<DynamicObject> object,
                                        ObjectForceGenerator* fg) {
    objectForceRegistry.applyForceOnObject(object.get(), fg);
}

void PhysicsManager::runPhysics(float duration) {
    applyGravity();
    objectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}

void PhysicsManager::addStaticGeometry(std::shared_ptr<StaticGeometrySource> obj, int minX, int maxX, int minZ, int maxZ, int gridSize) {
    staticGeometryRegistry.addStaticGeometry(obj, minX, maxX, minZ, maxZ, gridSize);
}

std::vector<BroadphaseCandidate> PhysicsManager::sweep() {
    std::vector<BroadphaseCandidate> results;

    for (auto object : dynamicObjectRegistry) {
            results.push_back(BroadphaseCandidate(object, staticGeometryRegistry.getStaticGeometry(object->getPosition())));
    }

    return results;
}