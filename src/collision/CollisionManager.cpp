#include "CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/physics/StaticObject.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/environment/EnvironmentManager.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ObjectContact.h"


// Make bounding shapes child classes from BoundingVolume. Then have a polymorphic checkCollision()
void CollisionManager::checkCameraCollisions() {
    // for (auto i = m_PhysicsManager.ObjectRegistry.begin(); i != m_PhysicsManager.ObjectRegistry.end(); i++) {
    //     if (isColliding(m_CameraManager.getCameraAABB(), i->boundingVolume)) {
            
    //         // need to stop motion along collision normal.
    //     }
    // }
}

void CollisionManager::checkDynamicObjectCollisions(float duration) {
    for (auto objectA : m_PhysicsManager.DynamicObjectRegistry) {
        for (auto& objectB : m_PhysicsManager.DynamicObjectRegistry) {
            if (objectA == objectB) continue;
            CollisionResult result = objectA->getBoundingVolume()->collideWith(*objectB->getBoundingVolume());
            if (result.collided) {
                std::cout << "found dynamic-dynamic with " << objectA->UID << " and " << objectB->UID << std::endl;
                auto pairKey = std::make_pair(objectA->UID, objectB->UID);
                if (contactManifolds.find(pairKey) != contactManifolds.end()) {
                    contactManifolds[pairKey].update(result);
                }
                else {
                    ContactManifold manifold;
                    manifold.bodyA = objectA;
                    manifold.bodyB = objectB;
                    objectA->getBoundingVolume()->populateContactManifold(*objectA->getBoundingVolume(), manifold, result);
                    contactManifolds[pairKey] = std::move(manifold);
                }

                resolveDDCollision(contactManifolds[pairKey]);
            }
        }
    }
}

void CollisionManager::checkDynamicStaticObjectCollisions(float duration) {
    for (auto objectA : m_PhysicsManager.StaticObjectRegistry) {
        for (auto objectB : m_PhysicsManager.DynamicObjectRegistry) {
            CollisionResult result = objectB->getBoundingVolume()->collideWith(*objectA->getBoundingVolume());
            if (result.collided) {
                std::cout << "found dynamic-static with " << objectA->UID << " and " << objectB->UID << std::endl;
                // if a contact manifold with that pair exists then operator on that otherwise create a new pair
                auto pairKey = std::make_pair(objectA->UID, objectB->UID);
                if (contactManifolds.find(pairKey) != contactManifolds.end()) {
                    contactManifolds[pairKey].update(result);
                } else {
                    ContactManifold manifold;
                    manifold.bodyA = objectB;
                    manifold.bodyB = nullptr;
                    objectB->getBoundingVolume()->populateContactManifold(*objectA->getBoundingVolume(), manifold, result);
                    contactManifolds[pairKey] = std::move(manifold);
                }
                // edit this, manifold already contains objectB
                resolveDSCollision(contactManifolds[pairKey], duration);
            }
        }
    }   
}

void CollisionManager::checkProjectileCollisions() {
    for (auto i = m_ProjectileManager.ProjectileRegistry.begin(); i != m_ProjectileManager.ProjectileRegistry.end();) {
        bool collisionDetected = false;
        for (auto object : m_PhysicsManager.DynamicObjectRegistry) {
            CollisionResult collisionResult = ((*i).m_ray.intersectRay(*object->getBoundingVolume()));
            std::cout << "HIT" << std::endl;
            m_PhysicsManager.applyProjectileForce(collisionResult.intersectionPoint, (*i).m_ray.direction, (*i).force, object);
            i = m_ProjectileManager.ProjectileRegistry.erase(i);
            collisionDetected = true;
            break;
        }
        if (!collisionDetected) {
            i++;
        }
    }
}

void CollisionManager::ProcessCollisions(float duration)  {
    checkProjectileCollisions();
    checkDynamicStaticObjectCollisions(duration);
    checkDynamicObjectCollisions(duration);
    checkCameraCollisions();
}