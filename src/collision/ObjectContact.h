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

struct ContactManifold {
    std::vector<ContactPoint*> contacts; // pointer to start of array
    int numContacts;
    PhysicsObject* bodyA;
    PhysicsObject* bodyB;
};

void addContactPoint(ContactManifold& manifold, const glm::vec3& position, const glm::vec3& normal, float penetrationDepth);
void resolveCollision(DynamicObject* bodyA, DynamicObject* bodyB, ContactManifold& manifold);
void resolveCollision(DynamicObject* dynamicObj, const ContactManifold& contact, float duration);
#endif