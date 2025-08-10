#include "ContactResolver.hpp"

#include "collision/CollisionManager.hpp"
#include "collision/ContactManifold.hpp"
#include "collision/shapes/OBB.hpp"
#include "physics/DynamicObject.hpp"
#include "physics/StaticObject.hpp"

ContactResolver::ContactResolver() {
    // gompertzNodes = populateGompertzLookUp();
    averageTime = 0.15f;
}

void ContactResolver::updateAverageTime(float duration) {
    float ALPHA = 0.10f;  // smoothing factor
    float DRIFT_TOLERANCE = 0.15f;
    this->averageTime = ALPHA * duration - (1 - ALPHA) * averageTime;
    float drift = (averageTime - referenceAverageTime) / referenceAverageTime;
    cumulativeDrift += drift;

    if (std::abs(cumulativeDrift) > DRIFT_TOLERANCE) {
        referenceAverageTime = averageTime;
        gompertzNodes = populateGompertzLookUp();
        cumulativeDrift = 0.0f;
    }
}

std::vector<float> ContactResolver::populateGompertzLookUp() {
    std::vector<float> lookUp;
    int numSteps = 0;
    float a = 1.0f;
    float b = 2.5f;  // increasing b shifts curve to the right, initial weight is lower
    float c = 1.0f;  // affects rate at which curve reaches maximum
    float timeStep = 0.015;
    if (this->averageTime > 0.0f) timeStep = averageTime;
    for (int i = 0; i < numSteps; i++) {
        float value = a * std::exp(-b * std::exp(-c * timeStep * i));
        lookUp.push_back(value);
    }

    return lookUp;
}

float ContactResolver::calculateContactWeight(ContactPoint* contact, float duration) {
    int index = contact->numFrames;
    // Ensure we don't go out of bounds of our lookup table
    if (index >= gompertzNodes.size() - 1) {
        index = gompertzNodes.size() - 1;
    }
    float frac = (duration - averageTime) / averageTime;
    frac = glm::clamp(frac, 0.0f, 1.0f);
    return gompertzNodes[index] * (1.0f - frac) + gompertzNodes[index + 1] * frac;
}

bool ContactPoint::operator==(const ContactPoint& other) const {
    const float positionTolerance = 0.1f;  // Adjust as needed
    const float normalTolerance = 0.1f;    // Adjust as needed
    const float depthTolerance = 0.1f;     // Adjust as needed

    if (this->hash() != other.hash()) {
        return false;
    }

    bool positionClose = glm::distance(position, other.position) < positionTolerance;
    bool normalClose = glm::dot(normal, other.normal) > (1.0f - normalTolerance);
    bool depthClose = std::abs(penetrationDepth - other.penetrationDepth) < depthTolerance;

    return positionClose && normalClose && depthClose;
}

size_t ContactPoint::hash() const {
    const float positionTolerance = 0.1f;  // Doubled the observed range
    const float normalTolerance = 0.1f;    // Assuming similar tolerance for normals
    const float depthTolerance = 0.1f;     // Assuming similar tolerance for depth

    size_t h = 0;
    auto roundToTolerance = [](float value, float tolerance) {
        return std::round(value / tolerance) * tolerance;
    };
    for (int i = 0; i < 3; ++i) {
        float roundedPos = roundToTolerance(position[i], positionTolerance);
        h ^= std::hash<float>{}(roundedPos) + 0x9e3779b9 + (h << 6) + (h >> 2);
    }
    for (int i = 0; i < 3; ++i) {
        float roundedNormal = roundToTolerance(normal[i], normalTolerance);
        h ^= std::hash<float>{}(roundedNormal) + 0x9e3779b9 + (h << 6) + (h >> 2);
    }
    float roundedDepth = roundToTolerance(penetrationDepth, depthTolerance);
    h ^= std::hash<float>{}(roundedDepth) + 0x9e3779b9 + (h << 6) + (h >> 2);

    return h;
}

ContactPoint::ContactPoint() {
    position = glm::vec3(0.0f);
    normal = glm::vec3(0.0f);
    penetrationDepth = 0.0f;
    frictionCoefficient = 0.0f;
    // FeatureID idBodyA = FeatureID::DEFAULT;
    // FeatureID idBodyB = FeatureID::DEFAULT;
    numFrames = 0;
}

void ContactResolver::addContactPoint(ContactManifold& manifold, const glm::vec3& position,
                                      const glm::vec3& normal, float penetrationDepth,
                                      const CollisionShape* boundingVolumeA,
                                      const CollisionShape* boundingVolumeB) {
    if (manifold.numContacts < manifold.maxContacts) {
        ContactPoint* contact = new ContactPoint;
        contact->position = position;
        contact->normal = normal;
        contact->penetrationDepth = penetrationDepth;
        // contact->idBodyA = boundingVolumeA->getFeatureID(position);
        // contact->idBodyB = boundingVolumeB->getFeatureID(position);
        manifold.contacts.push_back(contact);
        manifold.numContacts++;
    }
}

glm::vec3 ContactResolver::calculateMomentArm(const ContactManifold& manifold,
                                              DynamicObject* object) {
    switch (manifold.contacts.size()) {
        case 1:
            return calculateSingleContactMomentArm(manifold, object);
        case 2:
            return calculateTwoContactMomentArm(manifold, object);
        case 3:
            return calculateThreeContactMomentArm(manifold, object);
        default:
            return calculateMultiContactMomentArm(manifold, object);
    }
}

glm::vec3 ContactResolver::calculateSingleContactMomentArm(const ContactManifold& manifold,
                                                           DynamicObject* object) {
    const auto& contact = manifold.contacts[0];
    std::vector<int> furthestVertices =
        object->getBoundingVolume()->getFurthestVertices(contact->position);
    float knockOverFactor = 1.50f;
    float maxScore = 0.0f;
    int chosenCorner = 0;  // Default to first corner if no better option found
    if (furthestVertices.size() > 1) {
        for (int cornerIndex : furthestVertices) {
            glm::vec3 cornerVector =
                object->getBoundingVolume()->getVertexAtIndex(cornerIndex) - contact->position;
            float alignment =
                glm::dot(glm::normalize(cornerVector), glm::normalize(object->velocity));
            float length = glm::length(cornerVector);
            float cornerScore = alignment * length;
            if (cornerScore > maxScore) {
                maxScore = cornerScore;
                chosenCorner = cornerIndex;
            }
        }
    }

    return (object->getBoundingVolume()->getVertexAtIndex(chosenCorner) - contact->position) *
           knockOverFactor;
}

glm::vec3 ContactResolver::calculateTwoContactMomentArm(const ContactManifold& manifold,
                                                        DynamicObject* object) {
    const auto& contact1 = manifold.contacts[0];
    const auto& contact2 = manifold.contacts[1];

    glm::vec3 averageNormal = glm::normalize(contact1->normal + contact2->normal);
    glm::vec3 oppositeEdgeCenter = object->getBoundingVolume()->getOppositeEdgeCenter(
        {contact1->position, contact2->position}, averageNormal);
    glm::vec3 contactEdgeCenter = (contact1->position + contact2->position) / 2.0f;
    glm::vec3 momentArm = oppositeEdgeCenter - contactEdgeCenter;
    if (glm::dot(momentArm, averageNormal) < 0) {
        momentArm = -momentArm;
    }

    return momentArm;
}

glm::vec3 ContactResolver::calculateThreeContactMomentArm(const ContactManifold& manifold,
                                                          DynamicObject* object) {
    const auto& contact1 = manifold.contacts[0];
    const auto& contact2 = manifold.contacts[1];
    const auto& contact3 = manifold.contacts[2];

    // Calculate the center of the contact triangle
    glm::vec3 centerOfContactTriangle =
        (contact1->position + contact2->position + contact3->position) / 3.0f;

    // Find the corner of the object furthest from the center of the contact triangle
    std::vector<int> furthestVertices =
        object->getBoundingVolume()->getFurthestVertices(centerOfContactTriangle);

    float maxScore = 0.0f;
    int chosenCorner = 0;  // Default to first corner if no better option found

    for (int cornerIndex : furthestVertices) {
        glm::vec3 cornerVector =
            object->getBoundingVolume()->getVertexAtIndex(cornerIndex) - centerOfContactTriangle;
        float alignment = glm::dot(glm::normalize(cornerVector), glm::normalize(object->velocity));
        float length = glm::length(cornerVector);
        float cornerScore = alignment * length;
        if (cornerScore > maxScore) {
            maxScore = cornerScore;
            chosenCorner = cornerIndex;
        }
    }

    glm::vec3 averageNormal =
        glm::normalize(contact1->normal + contact2->normal + contact3->normal);
    glm::vec3 momentArm =
        object->getBoundingVolume()->getVertexAtIndex(chosenCorner) - centerOfContactTriangle;
    if (glm::dot(momentArm, averageNormal) < 0) {
        momentArm = -momentArm;
    }

    return momentArm;
}

glm::vec3 ContactResolver::calculateMultiContactMomentArm(const ContactManifold& manifold,
                                                          DynamicObject* object) {
    // // For 4 or more contacts, we'll look for the non-contact corner with the highest velocity
    // glm::vec3 highestVelocityCorner;
    // float maxVelocity = 0.0f;

    // for (int i = 0; i < object->getBoundingVolume()->getVertexCount(); i++) {
    //     glm::vec3 corner = object->getBoundingVolume()->ge(i);
    //     if (!isCornerInContact(corner, manifold)) {
    //         glm::vec3 r = corner - object->position;
    //         glm::vec3 cornerVelocity = object->velocity + glm::cross(object->angularVelocity, r);
    //         float velocityMagnitude = glm::length(cornerVelocity);

    //         if (velocityMagnitude > maxVelocity) {
    //             maxVelocity = velocityMagnitude;
    //             highestVelocityCorner = corner;
    //         }
    //     }
    // }

    // if (maxVelocity > 0.0f) {
    //     glm::vec3 nearestContactPoint = findNearestContactPoint(highestVelocityCorner, manifold);
    //     return highestVelocityCorner - nearestContactPoint;
    // }

    // // If all corners are in contact or stationary, return zero vector (no rotation)
    // return glm::vec3(0.0f);
}

// Helper functions

bool ContactResolver::isCornerInContact(const glm::vec3& corner, const ContactManifold& manifold) {
    for (const auto& contact : manifold.contacts) {
        if (glm::distance(corner, contact->position) < Config::EPSILON) {
            return true;
        }
    }
    return false;
}

glm::vec3 ContactResolver::findNearestContactPoint(const glm::vec3& point,
                                                   const ContactManifold& manifold) {
    glm::vec3 nearestPoint = manifold.contacts[0]->position;
    float minDistance = glm::distance(point, nearestPoint);

    for (size_t i = 1; i < manifold.contacts.size(); ++i) {
        float distance = glm::distance(point, manifold.contacts[i]->position);
        if (distance < minDistance) {
            minDistance = distance;
            nearestPoint = manifold.contacts[i]->position;
        }
    }

    return nearestPoint;
}

void ContactResolver::resolveCollision(const ContactManifold& manifold, DynamicObject* obj1,
                                       DynamicObject* obj2, const float duration) {
    const float epsilon = 0.01f;       // Coefficient of restitution
    const float frictionCoeff = 0.3f;  // Coefficient of friction
    const ContactPoint* contact = manifold.contacts[0];
    glm::vec3 ra = contact->position - obj1->position;
    glm::vec3 rb = contact->position - obj2->position;
    // linear and angular components
    glm::vec3 relativeVelocity =
        obj2->getVelocityAtPoint(contact->position) - obj1->getVelocityAtPoint(contact->position);
    float normalVelocity = glm::dot(relativeVelocity, contact->normal);
    // Skip if objects are separating
    if (normalVelocity > 0) return;
    //(r × n) · (I^-1 * (r × n))
    // https://physics.stackexchange.com/questions/350658/calculate-force-between-rotating-objects
    // lever arm
    float raCrossN = glm::length(glm::cross(ra, contact->normal));
    float rbCrossN = glm::length(glm::cross(rb, contact->normal));
    /*This term is analogous to a component of the moment of inertia. Recall that for a point mass,
    the moment of inertia is mr^2, where r is the distance from the axis of rotation.*/
    // effective mass of the system accounting for rotational inertia (scaling factor for change in
    // velocity)
    float deltaVelocityPerImpulse =
        obj1->inverseMass + obj2->inverseMass +  // linear component
        raCrossN * raCrossN *
            obj1->inverseInertiaTensorWorld[0][0] +  // rotational component for contact point 1
        rbCrossN * rbCrossN * obj2->inverseInertiaTensorWorld[0][0];  // contact point 2
    // Calculate impulse scalar J = (1 + epsilon) * effective mass * relative velocity
    float j = -(1.0f + epsilon) * normalVelocity;
    j /= deltaVelocityPerImpulse;
    // Apply impulse dv = (J / mass) * normal (these are equations of motion)
    glm::vec3 impulse = j * contact->normal;
    obj1->velocity -= obj1->inverseMass * impulse;
    obj2->velocity += obj2->inverseMass * impulse;
    // dw = I^-1 * (ra cross Jn)
    obj1->angularVelocity -= obj1->inverseInertiaTensorWorld * glm::cross(ra, impulse);
    obj2->angularVelocity += obj2->inverseInertiaTensorWorld * glm::cross(rb, impulse);
    // Friction impulse
    glm::vec3 tangent = glm::cross(glm::cross(contact->normal, relativeVelocity), contact->normal);
    if (glm::length2(tangent) > 0.0001f) {
        tangent = glm::normalize(tangent);
        float jt = -glm::dot(relativeVelocity, tangent);
        jt /= deltaVelocityPerImpulse;
        // Clamp friction impulse
        glm::vec3 frictionImpulse;
        if (std::abs(jt) < j * frictionCoeff)
            frictionImpulse = jt * tangent;
        else
            frictionImpulse = -j * frictionCoeff * tangent;
        obj1->velocity -= obj1->inverseMass * frictionImpulse;
        obj2->velocity += obj2->inverseMass * frictionImpulse;
        obj1->angularVelocity -= obj1->inverseInertiaTensorWorld * glm::cross(ra, frictionImpulse);
        obj2->angularVelocity += obj2->inverseInertiaTensorWorld * glm::cross(rb, frictionImpulse);
    }
    // Position correction to prevent sinking
    const float percent = 0.2f;  // usually 20% to 80%
    const float slop = 0.01f;    // usually 0.01 to 0.1
    glm::vec3 correction = std::max(manifold.contacts[0]->penetrationDepth - slop, 0.0f) /
                           (obj1->inverseMass + obj2->inverseMass) * percent *
                           manifold.contacts[0]->normal;
    obj1->position -= obj1->inverseMass * correction;
    obj2->position += obj2->inverseMass * correction;
}

void ContactResolver::resolveCollision(const ContactManifold& manifold, DynamicObject* dynamObj,
                                       const TerrainTriangle* staticObject, const float duration) {
    const float epsilon = 0.001f;      // Coefficient of restitution
    const float frictionCoeff = 0.3f;  // Coefficient of friction
    const float velocityThreshold = 0.1f;
    const float impulseScale = 0.9;
    const float beta = 0.01f;
    const float percent = 1.0f;  // this needs to be low for the backpack but who knows how it will
                                 // effect other objects
    const float slop = 0.1f;     // usually 0.01 to 0.1

    for (const auto& contact : manifold.contacts) {
        float contactWeight = calculateContactWeight(contact, duration);
        // Calculate relative velocity at contact point
        glm::vec3 r = calculateMomentArm(manifold, dynamObj);
        glm::vec3 velocityAtContact = dynamObj->velocity + glm::cross(dynamObj->angularVelocity, r);
        float normalVelocity = glm::dot(velocityAtContact, contact->normal);

        // Only proceed if objects are moving towards each other
        if (normalVelocity > 0) continue;

        // Calculate impulse scalar
        float rCrossN = glm::length(glm::cross(r, contact->normal));
        float impulseDenominator =
            dynamObj->inverseMass + rCrossN * rCrossN * dynamObj->inverseInertiaTensorWorld[0][0];
        // treat as inelastic at low velocities to reduce bounce
        float j = 0.0f;
        if (std::abs(normalVelocity) < velocityThreshold) {
            j = -normalVelocity / impulseDenominator +
                (beta / duration) *
                    std::max(contact->penetrationDepth - slop, 0.0f);  // Baumgarte stabilization
        } else
            j = -(1.0f + epsilon) * normalVelocity / impulseDenominator +
                (beta / duration) *
                    std::max(contact->penetrationDepth - slop, 0.0f);  // Baumgarte stabilization

        // Apply impulse
        glm::vec3 impulse = j * contact->normal * impulseScale * contactWeight;
        dynamObj->velocity += dynamObj->inverseMass * impulse;
        dynamObj->angularVelocity += dynamObj->inverseInertiaTensorWorld * glm::cross(r, impulse);

        // Friction impulse
        glm::vec3 tangent =
            velocityAtContact - (glm::dot(velocityAtContact, contact->normal) * contact->normal);
        if (glm::length2(tangent) > 0.0001f && glm::length(velocityAtContact) > 0.0001f) {
            tangent = glm::normalize(tangent);
            float jt = -glm::dot(velocityAtContact, tangent) / impulseDenominator * contactWeight;

            // Clamp friction impulse
            glm::vec3 frictionImpulse;
            if (std::abs(jt) < j * frictionCoeff)
                frictionImpulse = jt * tangent * contactWeight;
            else
                frictionImpulse = -j * frictionCoeff * tangent * contactWeight;

            dynamObj->velocity += dynamObj->inverseMass * frictionImpulse;
            dynamObj->angularVelocity +=
                dynamObj->inverseInertiaTensorWorld * glm::cross(r, frictionImpulse);
            float dampeningFactor = 0.98f;
            dynamObj->velocity *= dampeningFactor;
            dynamObj->angularVelocity *= dampeningFactor;
        }
    }

    // Position correction to prevent sinking
    glm::vec3 linearCorrection(0.0f);
    glm::vec3 angularCorrection(0.0f);

    for (const auto& contact : manifold.contacts) {
        float depth = std::max(contact->penetrationDepth - slop, 0.0f);
        glm::vec3 r = contact->position - dynamObj->position;

        // Calculate linear and angular corrections
        glm::vec3 correction = depth * contact->normal;
        linearCorrection += correction;
        angularCorrection += glm::cross(r, correction);
    }

    if (!manifold.contacts.empty()) {
        float numContacts = float(manifold.contacts.size());
        linearCorrection /= numContacts;
        angularCorrection /= numContacts;

        float maxCorrection = 0.01f;  // Adjust as needed
        linearCorrection = glm::clamp(linearCorrection, -maxCorrection, maxCorrection);

        // Apply linear correction
        if (dynamObj->inverseMass > 0) {
            dynamObj->translate(percent * linearCorrection);
        }

        // Apply angular correction
        glm::vec3 angularMove = dynamObj->inverseInertiaTensorWorld * angularCorrection;
        dynamObj->rotate(angularMove);
    }
}

void ContactResolver::resolveCollision(const ContactManifold& manifold,
                                       const TerrainTriangle* staticObject, DynamicObject* dynamObj,
                                       float duration) {
    resolveCollision(manifold, dynamObj, staticObject, duration);
}