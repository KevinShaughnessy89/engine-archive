#include "CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/CameraManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/StaticObject.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/environment/EnvironmentManager.h"
#include "/home/kevinshaughnessy89/engine/src/environment/ChunkManager.h"
#include "/home/kevinshaughnessy89/engine/src/environment/Terrain.h"
#include "/home/kevinshaughnessy89/engine/src/Core.h"
#include "/home/kevinshaughnessy89/engine/src/EventManager.h"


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
    numContacts = 0;
    maxContacts = 4;
    bodyA = nullptr;
    bodyB = nullptr;
    contacts.resize(maxContacts);
}

bool ContactManifold::contactsStillValid(const ContactPoint& current) {
    for (const auto& contact : contacts) {
        if (*contact == current) return true;
    }
    return false;
}

void ContactManifold::update(const CollisionResult* result, ContactResolver contactResolver) {
    ContactManifold newManifold;

    if (bodyA != nullptr && bodyB != nullptr) {
      bodyA->getNarrowBoundingVolume()->populateContactManifold(bodyB->getNarrowBoundingVolume(), newManifold, result, contactResolver);
    }
    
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
}

void CollisionManager::checkDynamicObjectCollisions(float duration) {
    for (auto objectA : Physics.DynamicObjectRegistry) {
        for (auto& objectB : Physics.DynamicObjectRegistry) {
            if (objectA == objectB) continue;
            CollisionResult* result = objectA->getBroadBoundingVolume()->collideWith(objectB->getBroadBoundingVolume());
            if (result->collided) {
                std::cout << "found dynamic-dynamic with " << objectA->UID << " and " << objectB->UID << std::endl;
                auto pairKey = std::make_pair(objectA->UID, objectB->UID);
                if (contactManifolds.find(pairKey) != contactManifolds.end()) {
                    contactManifolds[pairKey].update(result, Core::Contact());
                }
                else {
                    ContactManifold manifold;
                    manifold.bodyA = objectA;
                    manifold.bodyB = objectB;
                    objectA->getNarrowBoundingVolume()->populateContactManifold(objectA->getNarrowBoundingVolume(), manifold, result, Core::Contact());
                    contactManifolds[pairKey] = std::move(manifold);
                }

                Contact.resolveCollision(contactManifolds[pairKey], objectA, objectB, duration);
            }
        }
    }
}

void CollisionManager::checkDynamicStaticObjectCollisions(float duration) {
    for (auto objectA : Physics.StaticObjectRegistry) {
        for (auto objectB : Physics.DynamicObjectRegistry) {
            CollisionResult* result = objectB->getNarrowBoundingVolume()->collideWith(objectA->getNarrowBoundingVolume());
            if (result->collided) {
                std::cout << "found dynamic-static with " << objectA->UID << " and " << objectB->UID << std::endl;
                // if a contact manifold with that pair exists then operator on that otherwise create a new pair
                auto pairKey = std::make_pair(objectA->UID, objectB->UID);
                if (contactManifolds.find(pairKey) != contactManifolds.end()) {
                    contactManifolds[pairKey].update(result, Core::Contact());
                } else {
                    ContactManifold manifold;
                    manifold.bodyA = objectA;
                    manifold.bodyB = objectB;
                    objectB->getNarrowBoundingVolume()->populateContactManifold(objectA->getNarrowBoundingVolume(), manifold, result, Core::Contact());
                    contactManifolds[pairKey] = std::move(manifold);
                }
                Contact.resolveCollision(contactManifolds[pairKey], objectB, objectA, duration);
            }
        }
    }   
}

void CollisionManager::checkProjectileCollisions() {
    for (auto i = Projectiles.projectileRegistry.begin(); i != Projectiles.projectileRegistry.end();) {
        for (auto object : Physics.DynamicObjectRegistry) {
            object->narrowBoundingVolume->update(object);
            CollisionResult* result = object->narrowBoundingVolume->intersectRay(&(*i)->m_ray);
            if (result->collided) {
                std::cout << "HIT" << std::endl;
                Physics.applyProjectileForce(result->intersectionPoint, (*i)->m_ray.direction, (*i)->force, object);
            }

            i = Projectiles.clearResource(i);
        }
    }
}

void CollisionManager::checkCameraTerrainCollisions() {

    Terrain* currentTerrain = Chunks.getCurrentTerrain();
    glm::vec3 cameraPosition = Camera.getCameraPosition();

    glm::vec2 cameraMin = glm::vec2(
        cameraPosition.x - 1,
        cameraPosition.z - 1
    );
   glm::vec2 cameraMax = glm::vec2(
        cameraPosition.x + 1,
        cameraPosition.z + 1
    );

    std::vector<Triangle*> contactTriangles = currentTerrain->meshGrid->getTrianglesInArea(cameraMin, cameraMax);
    bool collisionDetected = false;
    for (const auto& triangle : contactTriangles) {

        CollisionResult* result = triangle->collideWithSphere(cameraPosition, Camera.sphereRadius);
        if (result->collided) {
            Camera.setTerrainHeight(currentTerrain->getTerrainHeight(cameraPosition, triangle));
            collisionDetected = true;
            delete result;
            result = nullptr;
            break;
        }

        delete result;
        result = nullptr;
    }

    Camera.setGroundedStatus(collisionDetected);
}

void CollisionManager::checkObjectTerrainCollisions() {
    static Triangle* lastIntersectionTriangle = nullptr;
    for (const DynamicObject* object : Physics.DynamicObjectRegistry) {
        
        glm::vec2 gridMin = glm::vec2(
            object->broadBoundingVolume->getMin().x - 0.1f,
            object->broadBoundingVolume->getMin().z - 0.1f
        );
        
        glm::vec2 gridMax = glm::vec2(
            object->broadBoundingVolume->getMax().x + 0.1f,
            object->broadBoundingVolume->getMax().z + 0.1f
        );

        // std::cout << "GRID - min: " << glm::to_string(gridMin) << " max: " << glm::to_string(gridMax) << std::endl;

        // std::cout << "searching " << contactTriangles.size() << " number of traingles" << std::endl;

        if (lastIntersectionTriangle) {
            CollisionResult* result = lastIntersectionTriangle->collideWith(object->narrowBoundingVolume);
            if (result->collided) {
                // std::cout << "found hull intersection" << std::endl;
                delete result;
                result = nullptr;
                return;
            } else {
                lastIntersectionTriangle = nullptr;
            } 
        }

        std::vector<Triangle*> contactTriangles = Chunks.getCurrentTerrain()->meshGrid->getTrianglesInArea(gridMin, gridMax);

        for (const auto& triangle : contactTriangles) {
            CollisionResult* result = triangle->collideWith(object->broadBoundingVolume);
            if (result->collided) {
                // std::cout << "found OBB intersection" << std::endl;
                delete result;
                result = triangle->collideWith(object->narrowBoundingVolume);
                if (result->collided) {
                    // std::cout << "found hull intersection" << std::endl;
                    lastIntersectionTriangle = triangle;
                    delete result;
                    result = nullptr;
                    return;
                }
            }
            delete result;
            result = nullptr;
            // std::cout << "this triangle was not a hit" << std::endl;
        }
    }
}

void CollisionManager::ProcessCollisions(float duration)  {
    static int iteration = 0;
    if (iteration == 3) {
        checkProjectileCollisions();
        checkDynamicStaticObjectCollisions(duration);
        checkDynamicObjectCollisions(duration);
        checkObjectTerrainCollisions();
        checkCameraTerrainCollisions();
        iteration = 0;  
    } else {
        iteration++;
    }
}