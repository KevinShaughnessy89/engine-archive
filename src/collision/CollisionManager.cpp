#include "CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/physics/StaticObject.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/environment/EnvironmentManager.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"
#include "/home/kevinshaughnessy89/engine/src/environment/Terrain.h"


bool ContactManifold::operator==(const ContactManifold& other) const {
    return bodyA->UID == other.bodyA->UID && bodyB->UID == other.bodyB->UID;
}

ContactManifold& ContactManifold::operator=(ContactManifold&& other) noexcept {
    if (this != &other) {
        // Move each member
        contacts = std::move(other.contacts);
        numContacts = other.numContacts;
        // maxContacts is const, so we don't move it
        bodyA = other.bodyA;
        bodyB = other.bodyB;

        // Reset the moved-from object
        other.contacts.clear();
        other.numContacts = 0;
        other.bodyA = nullptr;
        other.bodyB = nullptr;
    }
    return *this;
}

std::size_t ContactManifold::hash() const {
    std::size_t h1 = std::hash<std::string>{}(bodyA->UID);
    std::size_t h2 = std::hash<std::string>{}(bodyB->UID);
    return h1 ^ (h2 << 1);
}

ContactManifold::ContactManifold() {
    int numContacts = 0;
    const int maxContacts = 4;
    PhysicsObject* bodyA = nullptr;
    PhysicsObject* bodyB = nullptr;
}

bool ContactManifold::contactsStillValid(const ContactPoint& current) {
    for (const auto& contact : contacts) {
        if (*contact == current) return true;
    }
    return false;
}

void ContactManifold::update(const CollisionResult* result, ContactResolver contactResolver) {
    ContactManifold newManifold;
    bodyA->getBoundingVolume()->populateContactManifold(*bodyB->getBoundingVolume(), newManifold, result, contactResolver);
    
    //  // Log newContacts after populateContactManifold
    // std::cout << "New contacts after populateContactManifold:" << std::endl;
    // for (const auto& contact : newManifold.contacts) {
    //     std::cout << "Position: (" << contact->position.x << ", " << contact->position.y << ", " << contact->position.z << ") "
    //               << "Normal: (" << contact->normal.x << ", " << contact->normal.y << ", " << contact->normal.z << ") "
    //               << "Depth: " << contact->penetrationDepth << std::endl;
    // }
    
    
    // Remove contacts that are no longer present and update existing ones
    contacts.erase(std::remove_if(contacts.begin(), contacts.end(),
        [&newContacts = newManifold.contacts, &numContacts = this->numContacts](ContactPoint* oldContact) {
            auto it = std::find_if(newContacts.begin(), newContacts.end(),
                [&oldContact](const ContactPoint* newContact) {
                    return *oldContact == *newContact;
                });
            if (it != newContacts.end()) {
                // Update existing contact
                oldContact->position = (*it)->position;
                oldContact->normal = (*it)->normal;
                oldContact->penetrationDepth = (*it)->penetrationDepth;
                oldContact->numFrames++;
                // Mark this new contact as processed
                newContacts.erase(it);
                return false; // Keep this contact
            }
            numContacts--;
            return true; // Remove this contact
        }), contacts.end());

    // Add remaining new contacts
    for (const auto& newContact : newManifold.contacts) {
        if (numContacts < maxContacts) {
            contacts.push_back(newContact);
            numContacts++;
        }
    }

    // std::cout << "Contacts after update:" << std::endl;
    // for (const auto& contact : contacts) {
    //     std::cout << "Position: (" << contact->position.x << ", " << contact->position.y << ", " << contact->position.z << ") "
    //               << "Normal: (" << contact->normal.x << ", " << contact->normal.y << ", " << contact->normal.z << ") "
    //               << "Depth: " << contact->penetrationDepth 
    //               << "Frames: " << contact->numFrames << std::endl;
    // }

}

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
            CollisionResult* result = objectA->getBoundingVolume()->collideWith(*objectB->getBoundingVolume());
            if (result->collided) {
                std::cout << "found dynamic-dynamic with " << objectA->UID << " and " << objectB->UID << std::endl;
                auto pairKey = std::make_pair(objectA->UID, objectB->UID);
                if (contactManifolds.find(pairKey) != contactManifolds.end()) {
                    contactManifolds[pairKey].update(result, m_ContactResolver);
                }
                else {
                    ContactManifold manifold;
                    manifold.bodyA = objectA;
                    manifold.bodyB = objectB;
                    objectA->getBoundingVolume()->populateContactManifold(*objectA->getBoundingVolume(), manifold, result, m_ContactResolver);
                    contactManifolds[pairKey] = std::move(manifold);
                }

                m_ContactResolver.resolveCollision(contactManifolds[pairKey], objectA, objectB, duration);
            }
        }
    }
}

void CollisionManager::checkDynamicStaticObjectCollisions(float duration) {
    for (auto objectA : m_PhysicsManager.StaticObjectRegistry) {
        for (auto objectB : m_PhysicsManager.DynamicObjectRegistry) {
            CollisionResult* result = objectB->getBoundingVolume()->collideWith(*objectA->getBoundingVolume());
            if (result->collided) {
                std::cout << "found dynamic-static with " << objectA->UID << " and " << objectB->UID << std::endl;
                // if a contact manifold with that pair exists then operator on that otherwise create a new pair
                auto pairKey = std::make_pair(objectA->UID, objectB->UID);
                if (contactManifolds.find(pairKey) != contactManifolds.end()) {
                    contactManifolds[pairKey].update(result, m_ContactResolver);
                } else {
                    ContactManifold manifold;
                    manifold.bodyA = objectA;
                    manifold.bodyB = objectB;
                    objectB->getBoundingVolume()->populateContactManifold(*objectA->getBoundingVolume(), manifold, result, m_ContactResolver);
                    contactManifolds[pairKey] = std::move(manifold);
                }
                m_ContactResolver.resolveCollision(contactManifolds[pairKey], objectB, objectA, duration);
            }
        }
    }   
}

void CollisionManager::checkProjectileCollisions() {
    for (auto i = m_ProjectileManager.ProjectileRegistry.begin(); i != m_ProjectileManager.ProjectileRegistry.end();) {
        bool collisionDetected = false;
        for (auto object : m_PhysicsManager.DynamicObjectRegistry) {
            CollisionResult* result = ((*i).m_ray.intersectRay(*object->getBoundingVolume()));
            if (result->collided) {
                std::cout << "HIT" << std::endl;
                m_PhysicsManager.applyProjectileForce(result->intersectionPoint, (*i).m_ray.direction, (*i).force, object);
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

void CollisionManager::checkCameraTerrainCollisions() {

    glm::vec2 cameraMin = glm::vec2(
        m_CameraManager.getCameraPOS().x - 1,
        m_CameraManager.getCameraPOS().z - 1
    );
   glm::vec2 cameraMax = glm::vec2(
        m_CameraManager.getCameraPOS().x + 1,
        m_CameraManager.getCameraPOS().z + 1
    );

    std::vector<Triangle*> contactTriangles = m_Terrain->meshGrid->getTrianglesInArea(cameraMin, cameraMax);
    bool collisionDetected = false;
    // std::cout << "cameraMin: " << glm::to_string(cameraMin) << " cameraMax: " << glm::to_string(cameraMax) << std::endl;
    for (const auto& triangle : contactTriangles) {
        // std::cout << "testing a triangle. contactTriangles.size(): " << contactTriangles.size() << std::endl;

        CollisionResult* result = triangle->collideWithSphere(m_CameraManager.getCameraPOS(), m_CameraManager.sphereRadius);
        if (result->collided) {
            // std::cout << "BOOM" << std::endl;
            m_CameraManager.setTerrainHeight(m_Terrain->getTerrainHeight(m_CameraManager.getCameraPOS(), triangle));
            m_CameraManager.setCurrentTriangle(triangle);
            collisionDetected = true;
            delete result;
            result = nullptr;
            break;
        }

        delete result;
        result = nullptr;
    }

    m_CameraManager.setGroundedStatus(collisionDetected);
}

// void CollisionManager::checkCameraTerrainCollisions() {
//     Ray& cameraRay = m_CameraManager.getCameraRay();
//     std::vector<std::pair<Triangle, CollisionResult*>> adjacentTriangles;
    
//     for (int i = 0; i < m_Terrain->triangles.size(); i++) {
//         Triangle* triangle = &m_Terrain->triangles[i];

//         CollisionResult* result = triangle->intersectRay(m_CameraManager.getCameraRay());
//         if (result->collided) {
//             float distanceToGround = triangle->getDistanceAlongNormal(m_CameraManager.getCameraRay());
//             m_CameraManager.setTerrainHeight(distanceToGround);
//         }

//         result = triangle->sphereTriangleIntersection(m_CameraManager.getPosition(), m_CameraManager.getRadius());
//         if (result->collided) {
//             auto collisionTriangle = std::make_pair(triangle, result);
//             adjacentTriangles.push_back(collisionTriangle);
//         }

//         delete result;
//         result = nullptr;
//     }
//     if (adjacentTriangles.size() > 0) {
//         m_CameraManager.setAdjacentTriangles(adjacentTriangles);
//     }
// }

void CollisionManager::ProcessCollisions(float duration)  {
    checkProjectileCollisions();
    checkDynamicStaticObjectCollisions(duration);
    checkDynamicObjectCollisions(duration);
    checkCameraTerrainCollisions();
}

void CollisionManager::setTerrain(Terrain* terrain) {
    this->m_Terrain = terrain;
}