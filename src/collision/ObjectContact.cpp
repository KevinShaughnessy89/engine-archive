#include "ObjectContact.h"
#include "/home/kevinshaughnessy89/engine/src/physics/Object.h"

void ObjectContact::resolve(float duration) {
    resolveVelocity(duration);
    resolveInterpenetration(duration);
}

float ObjectContact::calculateSeperatingVelocity() const {
    glm::vec3 relativeVelocity = ContactObject[0]->getVelocity();
    if (ContactObject[1]) relativeVelocity -= ContactObject[1]->getVelocity();
    return glm::dot(relativeVelocity, contactNormal);
}

bool ObjectContact::calculatePenetrationDepth(float& depth, int& axis) {
    float minLength = 1000.0f; // Assuming a large enough initial value
    int carryAxis = 0;   

    for (int i = 0; i < 3; i++) {
        // Convert local min/max to world space
        float min1 = ContactObject[0]->aabb.min[i] + ContactObject[0]->aabb.center[i];
        float max1 = ContactObject[0]->aabb.max[i] + ContactObject[0]->aabb.center[i];
        float min2 = ContactObject[1]->aabb.min[i] + ContactObject[1]->aabb.center[i];
        float max2 = ContactObject[1]->aabb.max[i] + ContactObject[1]->aabb.center[i];

        // Calculate overlap along the i-th axis
        float overlap = std::min(max1, max2) - std::max(min1, min2);

        if (overlap < 0.0f) {
            // No intersection along this axis, so the AABBs are not intersecting at all
            return false;
        }

        // Find the minimum penetration depth
        if (overlap < minLength) {
            minLength = overlap;
            carryAxis = i;
        }
    }
    depth = minLength;
    axis = carryAxis;
    return true;
}

void ObjectContact::resolveVelocity(float duration) {
    float seperatingVelocity = calculateSeperatingVelocity();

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
    }
}

void ObjectContact::resolveInterpenetration(float duration) {

    float penetrationDepth = 0.0f;
    int axis = 0;
    if (calculatePenetrationDepth(penetrationDepth, axis)) {
        if (penetrationDepth > EPSILON) {
            
            std::cout << "penetration depth: " << penetrationDepth << " axis: " << axis << std::endl;
            float totalInverseMass = ContactObject[0]->getInverseMass();
            if (ContactObject[1]) totalInverseMass += ContactObject[1]->getInverseMass();

            if (totalInverseMass <= 0) return;

            float movePerInvMass = (penetrationDepth) / totalInverseMass;
            float movement_1;
            float movement_0 =  movePerInvMass * ContactObject[0]->getInverseMass();
            if (ContactObject[1]) movement_1 = movePerInvMass * -ContactObject[1]->getInverseMass();

            glm::vec3 currentPosition1 = ContactObject[0]->getPosition();
            float currentPosition_axis1 = currentPosition1[axis];
            glm::vec3 currentPosition2 = ContactObject[1]->getPosition();
            float currentPosition_axis2 = currentPosition2[axis];

            std::cout << "just calc'd - --- movement_0: " << movement_0 << " movement_1 " << movement_1 << std::endl;

            movement_0 += currentPosition_axis1;
            movement_1 += currentPosition_axis2;
            std::cout << "movement_0: " << movement_0 << " movement_1 " << movement_1 << std::endl;

            if (ContactObject[0]->staticFlag != 1) ContactObject[0]->setPositionXYZ(axis, movement_0);
            if (ContactObject[1]->staticFlag != 1) ContactObject[1]->setPositionXYZ(axis, movement_1);
        }
        else {
            return;
        }
   }
}