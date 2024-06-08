#include "ObjectContact.h"

void ObjectContact::resolve(float duration) {
    resolveVelocity(duration);
    //resolveInterpenetration(duration);
}

void ObjectContact::calculateSeperatingVelocity() const {
    glm::vec3 relativeVelocity = ContactObject[0]->getVelocity();
    if (ContactObject[1]) relativeVelocity -= ContactObject[1]->getVelocity()
    return relativeVelocity * contactNormal;
}

void ObjectContact::resolveVelocity(float duration) {
    float seperatingVelocity = calculateSeperatingVelocity()

    if (seperatingVelocity < 0) {// check if anything needs to be done (they are moving closer together)
        float newSeperatingVelocity = seperatingVelocity * restitution;
        float deltaVelocity = newSeperatingVelocity - seperatingVelocity;

        // apply change in velocity proprortional to objects mass
        float totalInverseMass = ContactObject[0]->getInverseMass();
        if (ContactObject[1]) totalInverseMass += ContactObject[1]->getInverseMass();

        if totalInverseMass <= 0) return

        float impulse = deltaVelocity / totalInverseMass;
        glm::vec3 impulsePerInverseMass = contactNormal * impulse;
        ContactObject[0]->setVelocity(ContactObject[0]->getVelocity() + impulsePerInverseMass * ContactObject[0]->getInverseMass());
        if (ContactObject[1]) {
            ContactObject[1]->setVelocity(ContactObject[1]->getVelocity() + impulsePerInverseMass * -ContactObject[1]->getInverseMass());
        }
    }
}