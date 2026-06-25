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

void PhysicsManager::addStaticGeometry(StaticGeometrySourcePtr obj, int minX, int maxX, int minZ, int maxZ, int gridSize) {
    staticGeometryRegistry.addStaticGeometry(obj, minX, maxX, minZ, maxZ, gridSize);
}

SweepReturnPair PhysicsManager::sweep() {

    std::vector<CollisionObjectPtr> dynamicObjects = dynamicObjectRegistry;

    std::vector<CollisionGeometryCandidatePair> staticGeometryPairs;

    for (auto dynamicObject : dynamicObjectRegistry) {
        staticGeometryPairs.push_back({
            dynamicObject,
            staticGeometryRegistry.getStaticGeometry(dynamicObject.position);
        })
    }

    return std::make_pair<staticGeometryPairs, dynamicObjects>;
}

ResolvedConstraint PhysicsManager::resolveKinematicMove(glm::vec3& newPosition, glm::vec3& newVelocity, CollisionShape boundingVolume) {
    
    std::vector<ContactManifoldPtr> results = Collision.checkIntersectionsAtPoint(newPosition, boundingVolume);

    return kinematicResolver.resolveCollisionConstraint(newPosition, newVelocity, results);

}

void PhysicsManager::onChunkCreated(const Event& event) {
    if (event.type == EventType::CHUNK_GENERATED_EVENT) {
        auto terrainSource = std::get<StaticGeometrySourcePtr>(event.data);
        Physics.addStaticGeometry(terrainSource, terrainSource->minX, terrainSource->maxX, terrainSource->minZ, terrainSource->maxZ, terrainSource->gridSize);
    }
}