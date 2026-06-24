#include "core/PrecompiledHeader.hpp"
#include "PhysicsManager.hpp"

#include "DynamicObject.hpp"
#include "GravityForceGenerator.hpp"
#include "PhysicsObject.hpp"
#include "ProjectileForceGenerator.hpp"
#include "StaticObject.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "core/Core.hpp"
#include "core/EventManager.hpp"
#include "core/Core.hpp"
#include "core/EventType.hpp"

void PhysicsManager::init() {
    SystemEvent.subscribe(EventType::CHUNK_GENERATED_EVENT, onChunkCreated);
}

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

std::vector<BroadphaseCandidatePair> PhysicsManager::sweep() {
    std::vector<BroadphaseCandidatePair> results;

    for (auto object : dynamicObjectRegistry) {
            results.push_back(BroadphaseCandidatePair(object, staticGeometryRegistry.getStaticGeometry(object->getPosition())));
    }

    return results;
}

std::vector<BroadphaseCandidateSingle> PhysicsManager::query(const glm::vec3& position, float radius) {
    std::vector<BroadphaseCandidateSingle> results;

    for (auto object : dynamicObjectRegistry) {
        if (glm::distance(object->getPosition(), position) <= radius) {
            results.push_back(BroadphaseCandidateSingle(object));
        }
    }
        
    results.push_back(BroadphaseCandidateSingle(staticObject));

    return results;
}

void PhysicsManager::onChunkCreated(const Event& event) {
    if (event.type == EventType::CHUNK_GENERATED_EVENT) {
        auto terrainSource = std::get<std::shared_ptr<StaticGeometrySource>>(event.data);
        Physics.addStaticGeometry(terrainSource, terrainSource->minX, terrainSource->maxX, terrainSource->minZ, terrainSource->maxZ, terrainSource->gridSize);
    }
}