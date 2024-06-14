#include "CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ObjectContact.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"

CollisionManager::CollisionManager(PhysicsManager* phys, ProjectileManager* proj) {
    _PhysicsManager = phys;
    _ProjectileManager = proj;
}

// Make bounding shapes child classes from BoundingVolume. Then have a polymorphic checkCollision()
void CollisionManager::checkCameraCollisions(Camera& camera) {
    for (auto i = _PhysicsManager->ObjectRegistry.begin(); i != _PhysicsManager->ObjectRegistry.end(); i++) {
        if (isColliding(camera.getCameraAABB(), i->getObjectAABB())) {
            
            // need to stop motion along collision normal.
        }
    }
}

void CollisionManager::checkObjectCollisions(float duration) {
    for (auto i =_PhysicsManager-> ObjectRegistry.begin(); i != _PhysicsManager->ObjectRegistry.end(); i++) {
        for (auto j = _PhysicsManager->ObjectRegistry.begin(); j != _PhysicsManager->ObjectRegistry.end() && i != j; j++) {
            if (isColliding(i->getObjectAABB(), j->getObjectAABB()) == 1) {
                //std::cout << "collision detected: " << i->UID << " hit " << j->UID << std::endl;
                ObjectContact contact(&(*i),&(*j));
                contact.resolve(duration);
            }
        }
    }
}

void CollisionManager::checkProjectileCollisions() {
    for (auto i = _ProjectileManager->ProjectileRegistry.begin(); i != _ProjectileManager->ProjectileRegistry.end(); i++) {
        for (auto j = _PhysicsManager->ObjectRegistry.begin(); j != _PhysicsManager->ObjectRegistry.end(); i++) {
            if (isIntersecting(i->m_ray, j->aabb)) {
                std::cout << "HIT" << std::endl;
            }
        }
    }
}

void CollisionManager::ProcessCollisions(Camera& _CameraManager, float duration)  {
    checkProjectileCollisions();
    checkObjectCollisions(duration);
    checkCameraCollisions(_CameraManager);
}