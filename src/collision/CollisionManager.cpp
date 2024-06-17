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
              //  std::cout << "collision detected: " << i->UID << " hit " << j->UID << std::endl;
                ObjectContact contact(&(*i),&(*j));
                contact.resolve(duration);
            }
        }
    }
}

float tmin = 0.0f;
glm::vec3 pointIntersection = glm::vec3(0.0f, 0.0f, 0.0f); // these aren't being used right now

void CollisionManager::checkProjectileCollisions() {
    for (auto i = _ProjectileManager->ProjectileRegistry.begin(); i != _ProjectileManager->ProjectileRegistry.end();) {
    bool collisionDetected = false;
        for (auto j = _PhysicsManager->ObjectRegistry.begin(); j != _PhysicsManager->ObjectRegistry.end(); j++) {
            if (intersectRayAABB(i->m_ray, j->aabb, tmin, pointIntersection)) {
                std::cout << "HIT" << std::endl;
                // process projectile collision
                i = _ProjectileManager->ProjectileRegistry.erase(i);
                collisionDetected = true;
                break;
            }
        }
        if (!collisionDetected) {
            i++;
        }
    }
}

void CollisionManager::ProcessCollisions(Camera& _CameraManager, float duration)  {
    checkProjectileCollisions();
    checkObjectCollisions(duration);
    checkCameraCollisions(_CameraManager);
}