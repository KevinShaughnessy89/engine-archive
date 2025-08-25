#include "ContactResolver.hpp"

#include "collision/CollisionManager.hpp"
#include "collision/ContactManifold.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "physics/DynamicObject.hpp"
#include "physics/StaticObject.hpp"

ContactResolver::ContactResolver() {
    gompertzNodes = populateGompertzLookUp();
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
    int numSteps = 10;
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

void ContactResolver::resolveCollision(const ContactManifold& manifold, const float duration) {
    DynamicObject* dynamObj = static_cast<DynamicObject*>(manifold.bodyA);
    Sphere* dynamObjSphere = dynamObj->getBoundingSphere();

    if (manifold.contacts.empty()) return;

    const float epsilon = 0.0f;                // ZERO restitution = no bouncing
    const float minPenetrationDepth = 0.005f;  // Reduced threshold for more responsive correction
    const float frictionCoeff = 0.7f;          // Higher friction to dampen sliding
    const float velocityThreshold = 2.0f;      // Higher threshold for inelastic treatment
    const float impulseScale = 0.1f;           // Keep as-is
    const float beta = 0.25f;                  // REDUCED Baumgarte factor (was causing instability)
    const float percent = 0.4f;                // MUCH less aggressive position correction
    const float slop = 0.01f;                  // Smaller slop for tighter contact
    const float maxLinearCorrection =
        100.0f;                               // Much smaller max correction to prevent overshooting
    const float maxImpulse = 200.0f;          // Reduced max impulse
    const float angularImpulseScale = 100.f;  // Scale down angular impulse
    const float maxImpulsePerMass = 50.0f;    // Scale impulse by mass
    const float resterImpulseLimit = 5.0f;    // Very small impulses for resting objects
    const float resterVelocityLimit = 3.0f;   // Consider "resting" below this speed
    const float globalVelocityDamping = 0.6f;
    // Apply to all contacts
    const float restingVelocityDamping = 0.1f;  // Heavy damping for resting
    const float contactDamping = 0.8f;          // Dampen during contact

    bool enableLogging = true;

    // Process each contact individually with updated velocities
    for (const auto& contact : manifold.contacts) {
        // Recalculate velocities for each contact (important!)
        if (enableLogging) {
            std::cout << "\n=== COLLISION RESOLUTION START ===\n";
            std::cout << "Total contacts: " << manifold.contacts.size() << "\n";
            std::cout << "Object position: " << glm::to_string(dynamObj->position) << "\n";
            std::cout << "Object velocity: " << glm::to_string(dynamObj->velocity) << "\n";
            std::cout << "Object velocity magnitude: " << glm::length(dynamObj->velocity) << "\n";

            // Quick scan of all contacts
            int movingAwayCount = 0;
            int shallowCount = 0;
            float maxPenetration = 0.0f;

            for (const auto& contact : manifold.contacts) {
                glm::vec3 r = contact->position - dynamObj->position;
                glm::vec3 velocityAtContact =
                    dynamObj->velocity + glm::cross(dynamObj->angularVelocity, r);
                float normalVelocity = glm::dot(velocityAtContact, contact->normal);

                if (normalVelocity > 0.0f) movingAwayCount++;
                if (contact->penetrationDepth <= slop) shallowCount++;
                maxPenetration = std::max(maxPenetration, contact->penetrationDepth);
            }

            std::cout << "Contacts moving away: " << movingAwayCount << "\n";
            std::cout << "Contacts with shallow penetration: " << shallowCount << "\n";
            std::cout << "Max penetration depth: " << maxPenetration << "\n";
            std::cout << "=====================================\n";
        }

        glm::vec3 r = contact->position - dynamObj->position;
        glm::vec3 velocityAtContact = dynamObj->velocity + glm::cross(dynamObj->angularVelocity, r);
        float normalVelocity = glm::dot(velocityAtContact, contact->normal);

        // Always do positional correction if there's penetration
        bool needsPositionCorrection = contact->penetrationDepth > slop;

        // Only skip velocity resolution if separating
        bool needsVelocityResolution = normalVelocity <= 0.0f;

        if (enableLogging) {
            std::cout << "Contact position: " << glm::to_string(contact->position) << "\n";
            std::cout << "Contact normal: " << glm::to_string(contact->normal) << "\n";
            std::cout << "Penetration depth: " << contact->penetrationDepth << "\n";
            std::cout << "Normal velocity: " << normalVelocity << "\n";
        }

        if (needsVelocityResolution) {  // Calculate impulse denominator
            glm::vec3 rCrossN = glm::cross(r, contact->normal);
            glm::vec3 Iinv_rCrossN = dynamObj->inverseInertiaTensorWorld * rCrossN;
            float impulseDenominator = dynamObj->inverseMass + glm::dot(rCrossN, Iinv_rCrossN);

            // Prevent division by zero
            if (impulseDenominator < 1e-6f) continue;

            // Calculate Baumgarte stabilization term
            float baumgarte = (beta / duration) * std::max(contact->penetrationDepth - slop, 0.0f);

            // Calculate normal impulse with anti-bounce logic
            float j = 0.0f;
            if (std::abs(normalVelocity) < velocityThreshold) {
                j = (-normalVelocity + baumgarte) / impulseDenominator;
            } else {
                j = (-(1.0f + epsilon) * normalVelocity + baumgarte) / impulseDenominator;
            }

            // CRITICAL: Detect and handle resting/low-velocity contacts
            bool isRestingContact = (std::abs(normalVelocity) < resterVelocityLimit &&
                                     glm::length(dynamObj->velocity) < resterVelocityLimit);

            if (isRestingContact) {
                // For resting contacts, use much gentler impulses
                j = std::min(j, resterImpulseLimit / dynamObj->inverseMass);

                if (enableLogging) {
                    std::cout << "RESTING CONTACT - Limited impulse to: " << j << "\n";
                }
            } else {
                // For moving contacts, scale by mass and clamp
                float massScaledLimit = maxImpulsePerMass / dynamObj->inverseMass;
                j = std::min(j, massScaledLimit);
            }

            j = std::max(j, 0.0f);

            // Additional check: if penetration is tiny, don't apply large impulses
            if (contact->penetrationDepth < slop * 2.0f &&
                j > resterImpulseLimit / dynamObj->inverseMass) {
                j = resterImpulseLimit / dynamObj->inverseMass;
                if (enableLogging) {
                    std::cout << "SHALLOW PENETRATION - Reduced impulse\n";
                }
            }

            if (j > maxImpulse) j = maxImpulse;

            glm::vec3 normalImpulse = j * contact->normal;

            // Apply normal impulse immediately
            dynamObj->velocity += dynamObj->inverseMass * normalImpulse;
            dynamObj->angularVelocity += dynamObj->inverseInertiaTensorWorld *
                                         glm::cross(r, normalImpulse) * angularImpulseScale;

            if (enableLogging) {
                std::cout << "Normal impulse scalar j: " << j << "\n";
                std::cout << "Normal impulse vector: " << glm::to_string(normalImpulse) << "\n";
                std::cout << "Velocity after impulse: " << glm::to_string(dynamObj->velocity)
                          << "\n";
                std::cout << "Angular velocity after impulse: "
                          << glm::to_string(dynamObj->angularVelocity) << "\n";
            }

            // AGGRESSIVE VELOCITY DAMPING after impulse
            if (isRestingContact) {
                // Heavy damping for resting objects
                dynamObj->velocity *= restingVelocityDamping;
                dynamObj->angularVelocity *= restingVelocityDamping;
            } else {
                // Moderate damping for all contacts
                dynamObj->velocity *= globalVelocityDamping;
                dynamObj->angularVelocity *= contactDamping;
            }

            // Recalculate velocity after normal impulse for friction
            velocityAtContact = dynamObj->velocity + glm::cross(dynamObj->angularVelocity, r);
            normalVelocity = glm::dot(velocityAtContact, contact->normal);

            // Friction calculation
            glm::vec3 tangentialVelocity = velocityAtContact - normalVelocity * contact->normal;
            float tangentialSpeed = glm::length(tangentialVelocity);

            if (tangentialSpeed > 1e-6f) {
                glm::vec3 tangent = tangentialVelocity / tangentialSpeed;

                // Calculate friction impulse denominator
                glm::vec3 rCrossT = glm::cross(r, tangent);
                glm::vec3 Iinv_rCrossT = dynamObj->inverseInertiaTensorWorld * rCrossT;
                float frictionDenominator = dynamObj->inverseMass + glm::dot(rCrossT, Iinv_rCrossT);

                if (frictionDenominator > 1e-6f) {
                    float jt = -tangentialSpeed / frictionDenominator;

                    // Coulomb friction law
                    float maxFriction = frictionCoeff * j;
                    jt = glm::clamp(jt, -maxFriction, maxFriction);

                    glm::vec3 frictionImpulse = jt * tangent;

                    if (enableLogging) {
                        std::cout << "Friction tangent: " << glm::to_string(tangent) << "\n";
                        std::cout << "Friction scalar jt: " << jt << "\n";
                        std::cout << "Friction impulse: " << glm::to_string(frictionImpulse)
                                  << "\n";
                    }

                    // Apply friction impulse
                    dynamObj->velocity += dynamObj->inverseMass * frictionImpulse;
                    dynamObj->angularVelocity +=
                        dynamObj->inverseInertiaTensorWorld * glm::cross(r, frictionImpulse);
                }
            }
        }

        // Apply positional correction for this contact immediately
        if (needsPositionCorrection) {
            float correctionMagnitude = percent * (contact->penetrationDepth - slop);
            glm::vec3 positionCorrection = correctionMagnitude * contact->normal;

            // Clamp correction to prevent overshooting
            if (glm::length(positionCorrection) > maxLinearCorrection) {
                positionCorrection = glm::normalize(positionCorrection) * maxLinearCorrection;
            }

            if (enableLogging) {
                std::cout << "Position correction: " << glm::to_string(positionCorrection) << "\n";
            }

            if (dynamObj->inverseMass > 0.0f) {
                dynamObj->translate(positionCorrection);
                dynamObj->translateBoundingVolumes(positionCorrection);

                // Optional: Apply small rotational correction for better contact
                glm::vec3 angularCorrection =
                    dynamObj->inverseInertiaTensorWorld *
                    glm::cross(r, positionCorrection * 0.1f);  // Reduced angular correction
                dynamObj->rotate(angularCorrection);
            }
        }
    }
}