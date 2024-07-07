#include "CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ObjectContact.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"

// Make bounding shapes child classes from BoundingVolume. Then have a polymorphic checkCollision()
void CollisionManager::checkCameraCollisions() {
    for (auto i = m_PhysicsManager.ObjectRegistry.begin(); i != m_PhysicsManager.ObjectRegistry.end(); i++) {
        if (isColliding(m_CameraManager.getCameraAABB(), i->workingAABB)) {
            
            // need to stop motion along collision normal.
        }
    }
}

void CollisionManager::checkObjectCollisions(float duration) {
    for (auto i = m_PhysicsManager.ObjectRegistry.begin(); i != m_PhysicsManager.ObjectRegistry.end(); i++) {
        for (auto j = m_PhysicsManager.ObjectRegistry.begin(); j != m_PhysicsManager.ObjectRegistry.end() && i != j; j++) {
            if (isColliding(i->workingAABB, j->workingAABB) == 1) {
              //  std::cout << "collision detected: " << i->UID << " hit " << j->UID << std::endl;
                ObjectContact contact(&(*i),&(*j));
                contact.resolve(duration);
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
            if (intersectRayAABB(i->m_ray, j->workingAABB, tmin, pointIntersection) && j->staticFlag != 1) {
                std::cout << "HIT at pointIntersection " << glm::to_string(pointIntersection) << "with " << j->UID 
                << " at position " << j->position.x << ", " << j->position.y << ", " << j->position.z << ". Ray: " 
                << i->m_ray << " AABB: " << j->workingAABB << std::endl;
                m_PhysicsManager.applyProjectileForce(pointIntersection, i->m_ray.direction, i->force, &(*j));
                i = m_ProjectileManager.ProjectileRegistry.erase(i);
                collisionDetected = true;
                break;
            }
        }
        if (!collisionDetected) {
            i++;
        }
    }
}

void CollisionManager::ProcessCollisions(float duration)  {
    checkProjectileCollisions();
    checkObjectCollisions(duration);
    checkCameraCollisions();
}