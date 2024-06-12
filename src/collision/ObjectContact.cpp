#include "ObjectContact.h"

void ObjectContact::resolve(float duration) {
    resolveVelocity(duration);
    //resolveInterpenetration(duration);
}

float ObjectContact::calculateSeperatingVelocity() const {
    glm::vec3 relativeVelocity = ContactObject[0]->getVelocity();
    if (ContactObject[1]) relativeVelocity -= ContactObject[1]->getVelocity();
    return glm::dot(relativeVelocity, contactNormal);
}

void ObjectContact::resolveVelocity(float duration) {
    float seperatingVelocity = calculateSeperatingVelocity();
    // std::cout << "seperatingVelocity: " << seperatingVelocity << std::endl;
    // std::cout << "contactNormal: " << glm::to_string(contactNormal) << std::endl;

    if (seperatingVelocity < 0) { // check if anything needs to be done (they are moving closer together)
        float newSeperatingVelocity = -seperatingVelocity * restitution;
        float deltaVelocity = newSeperatingVelocity - seperatingVelocity;

        float totalInverseMass = ContactObject[0]->getInverseMass();
        if (ContactObject[1]) totalInverseMass += ContactObject[1]->getInverseMass();

        if (totalInverseMass <= 0) return;

        float impulse = deltaVelocity / totalInverseMass;
        glm::vec3 impulsePerInverseMass = contactNormal * impulse;
        glm::vec3 collisionForce_0 = (impulsePerInverseMass * ContactObject[0]->getInverseMass()) / duration;
        glm::vec3 collisionForce_1 = (impulsePerInverseMass * ContactObject[1]->getInverseMass()) / duration;
        
        glm::vec3 accForce_0 = ContactObject[0]->getForceAcc();
        glm::vec3 accForce_1 = ContactObject[1]->getForceAcc();

        accForce_0 = (glm::dot(accForce_0, contactNormal) / glm::length(contactNormal)) * contactNormal;
        accForce_1 = (glm::dot(accForce_1, contactNormal) / glm::length(contactNormal)) * contactNormal;
        
        ContactObject[0]->addForce(collisionForce_0);
        ContactObject[0]->addForce(-accForce_0);
        ContactObject[1]->addForce(collisionForce_1);
        ContactObject[1]->addForce(-accForce_1);

        // std::cout << " collisionForce_0: " << glm::to_string(collisionForce_0) << std::endl;
        // std::cout << "collisionForce_1:  " << glm::to_string(collisionForce_1) << std::endl;
        // std::cout << " collisionForce_0: " << glm::to_string(collisionForce_0) << std::endl;

    }
}