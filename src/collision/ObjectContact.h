#ifndef _OBJECTCONTACT
#define _OBJECTCONTACT

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
class PhysicsObject;
class DynamicObject;
class StaticObject;

struct ContactPoint {
    glm::vec3 position;
    glm::vec3 normal;
    float penetrationDepth;
    float frictionCoefficient;
};

class ContactManifold {
    std::vector<ContactPoint*> contacts; // pointer to start of array
    int numContacts;
    const int maxContacts = 4;
    PhysicsObject* bodyA;
    PhysicsObject* bodyB;

    void update(const Shape& obj1, const Shape& obj2, CollisionResult result) {
        std::vector<ContactPoint*> newContacts = obj1.populateContactManifold(obj2, *this, result);

        // remove contact points if no longer valid
        contact.erase(std::remove_if(contact.begin(), contacts.end(), 
                [&](const ContactPoint& contact) {
                    if (contactStillValid(contact)) {
                        updateContacts();
                        return false;
                    } 
                        else return true;
                    }
        ));

        // reduce contact points
    }

    bool contactsStillValid(const ContactPoint& contact) {

    }
};

void addContactPoint(ContactManifold& manifold, const glm::vec3& position, const glm::vec3& normal, float penetrationDepth);
void resolveCollision(DynamicObject* bodyA, DynamicObject* bodyB, ContactManifold& manifold);
void resolveCollision(DynamicObject* dynamicObj, const ContactManifold& contact, float duration);
#endif