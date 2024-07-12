#include "CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/environment/EnvironmentManager.h"


// Make bounding shapes child classes from BoundingVolume. Then have a polymorphic checkCollision()
void CollisionManager::checkCameraCollisions() {
    // for (auto i = m_PhysicsManager.ObjectRegistry.begin(); i != m_PhysicsManager.ObjectRegistry.end(); i++) {
    //     if (isColliding(m_CameraManager.getCameraAABB(), i->boundingVolume)) {
            
    //         // need to stop motion along collision normal.
    //     }
    // }
}

void CollisionManager::checkObjectCollisions(float duration) {
    for (auto i = m_PhysicsManager.ObjectRegistry.begin(); i != m_PhysicsManager.ObjectRegistry.end(); i++) {
        for (auto j = m_PhysicsManager.ObjectRegistry.begin(); j != m_PhysicsManager.ObjectRegistry.end() && i != j; j++) {
            if ((*i)->boundingVolume->isColliding(*(*j)->boundingVolume)) {
              //  std::cout << "collision detected: " << i->UID << " hit " << j->UID << std::endl;
               // ObjectContact contact(&(*i),&(*j));
               // contact.resolve(duration);
            }
        }
    }
}

float tmin = 0.0f;
glm::vec3 pointIntersection = glm::vec3(0.0f, 0.0f, 0.0f);
void CollisionManager::checkProjectileCollisions() {
    for (auto i = m_ProjectileManager.ProjectileRegistry.begin(); i != m_ProjectileManager.ProjectileRegistry.end();) {
    bool collisionDetected = false;
        for (auto j = m_PhysicsManager.ObjectRegistry.begin(); j != m_PhysicsManager.ObjectRegistry.end(); j++) {
            if ((*j)->UID == "backpack") {
                CollisionResult collisionResult = ((*i).m_ray.isColliding(*(*j)->boundingVolume));
                if (collisionResult && (*j)->assetType == PhysicsObject::Type::DynamicObject) {
                    std::cout << "HIT" << std::endl;
                    m_PhysicsManager.applyProjectileForce(collisionResult.intersectionPoint, (*i).m_ray.direction, (*i).force, (*j));
                    i = m_ProjectileManager.ProjectileRegistry.erase(i);
                    collisionDetected = true;
                    break;
                }
            }
        }
        if (!collisionDetected) {
            i++;
        }
    }
}

void CollisionManager::checkEnvironmentCollision(float duration) {
    // for (auto i = m_EnvironmentManager.EnvironmentRegistry.begin(); i != m_EnvironmentManager.EnvironmentRegistry.end(); i++) {
    //     for (auto j = m_PhysicsManager.ObjectRegistry.begin(); j != m_PhysicsManager.ObjectRegistry.end(); j++) {
    //         if ((*j)->boundingVolume->isColliding((*i)->boundingVolume)) {
    //             //ObjectContact contact(&(*j),&(*i));
    //            // contact.resolve(duration);
    //         }
    //     }
    // }
}

void CollisionManager::ProcessCollisions(float duration)  {
    checkProjectileCollisions();
    checkObjectCollisions(duration);
    checkCameraCollisions();
    checkEnvironmentCollision(duration);
}