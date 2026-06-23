#include "core/PrecompiledHeader.hpp"
#include "ContactResolver.hpp"

#include "collision/CollisionManager.hpp"
#include "collision/ContactManifold.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "environment/TerrainTriangle.hpp"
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

void ContactResolver::resolveCollisionImpulse(const ContactManifold& manifold, float duration) {
    if (manifold.bodyA == nullptr) return;

    DynamicObject* dynamObj = dynamic_cast<DynamicObject*>(manifold.bodyA);
    TerrainTriangle* terrainTriangle = dynamic_cast<TerrainTriangle*>(manifold.terrainTriangle);

    if (terrainTriangle && !manifold.bodyB) {
        return resolveCollisionImpulse(manifold, dynamObj, duration);
    }

    return resolveCollisionImpulse(manifold, dynamObj, dynamic_cast<DynamicObject*>(manifold.bodyB),
                            duration);
}

void ContactResolver::resolveCollisionImpulse(const ContactManifold& manifold, DynamicObject* obj1,
                                       DynamicObject* obj2, const float duration) {
    if (manifold.contacts.empty()) {
        return;
    }

    const float epsilon = 0.0f;                // ZERO restitution = no bouncing
    const float minPenetrationDepth = 0.005f;  // Reduced threshold for more responsive correction
    const float frictionCoeff = 0.7f;          // Higher friction to dampen sliding
    const float velocityThreshold = 2.0f;      // Higher threshold for inelastic treatment
    const float impulseScale = 2.0f;           // Keep as-is
    const float beta = 0.25f;                  // REDUCED Baumgarte factor (was causing instability)
    const float percent = 0.4f;                // MUCH less aggressive position correction
    const float slop = 0.01f;                  // Smaller slop for tighter contact
    const float maxLinearCorrection =
        100.0f;                               // Much smaller max correction to prevent overshooting
    const float maxImpulse = 20.0f;          // Reduced max impulse
    const float angularImpulseScale = 200.f;  // Scale down angular impulse
    const float maxImpulsePerMass = 50.0f;    // Scale impulse by mass
    const float resterImpulseLimit = 0.5f;    // Very small impulses for resting objects
    const float resterVelocityLimit = 5.f;    // Consider "resting" below this speed
    const float globalVelocityDamping = 1.f;
    // Apply to all contacts
    const float restingVelocityDamping = 0.97f;  // Heavy damping for resting
    const float contactDamping = 0.98f;          // Dampen during contact

    bool enableLogging = false;

    if (enableLogging) {
        // Quick scan of all contacts
        int movingAwayCount = 0;
        int shallowCount = 0;
        float maxPenetration = 0.0f;

        for (const auto& contact : manifold.contacts) {
            // For object-object, we need to check relative velocity
            glm::vec3 relativeVelocity = obj2->getVelocityAtPoint(contact->position) -
                                         obj1->getVelocityAtPoint(contact->position);
            float normalVelocity = glm::dot(relativeVelocity, contact->normal);
            if (normalVelocity > 0.0f) movingAwayCount++;
            if (contact->penetrationDepth <= slop) shallowCount++;
            maxPenetration = std::max(maxPenetration, contact->penetrationDepth);
        }
    }

    // Process each contact individually with updated velocities
    for (const auto& contact : manifold.contacts) {
        // Calculate relative velocity at contact point (recalculated each iteration)
        glm::vec3 ra = contact->position - obj1->position;
        glm::vec3 rb = contact->position - obj2->position;

        glm::vec3 relativeVelocity = obj2->getVelocityAtPoint(contact->position) -
                                     obj1->getVelocityAtPoint(contact->position);
        float normalVelocity = glm::dot(relativeVelocity, contact->normal);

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

        if (needsVelocityResolution) {
            // Calculate impulse denominator for both objects
            glm::vec3 raCrossN = glm::cross(ra, contact->normal);
            glm::vec3 rbCrossN = glm::cross(rb, contact->normal);
            glm::vec3 Iinv_raCrossN = obj1->inverseInertiaTensorWorld * raCrossN;
            glm::vec3 Iinv_rbCrossN = obj2->inverseInertiaTensorWorld * rbCrossN;

            float impulseDenominator = obj1->inverseMass + obj2->inverseMass +
                                       glm::dot(raCrossN, Iinv_raCrossN) +
                                       glm::dot(rbCrossN, Iinv_rbCrossN);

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
            float combinedVelocity =
                (glm::length(obj1->velocity) + glm::length(obj2->velocity)) * 0.5f;
            bool isRestingContact = (std::abs(normalVelocity) < resterVelocityLimit &&
                                     combinedVelocity < resterVelocityLimit);

            if (isRestingContact) {
                // For resting contacts, use much gentler impulses
                float combinedInverseMass = obj1->inverseMass + obj2->inverseMass;
                j = std::min(j, resterImpulseLimit / combinedInverseMass);

                if (enableLogging) {
                    std::cout << "RESTING CONTACT - Limited impulse to: " << j << "\n";
                }
            } else {
                // For moving contacts, scale by mass and clamp
                float combinedInverseMass = obj1->inverseMass + obj2->inverseMass;
                float massScaledLimit = maxImpulsePerMass / combinedInverseMass;
                j = std::min(j, massScaledLimit);
            }

            j = std::max(j, 0.0f);

            // Additional check: if penetration is tiny, don't apply large impulses
            if (contact->penetrationDepth < slop * 2.0f &&
                j > resterImpulseLimit / (obj1->inverseMass + obj2->inverseMass)) {
                j = resterImpulseLimit / (obj1->inverseMass + obj2->inverseMass);
                if (enableLogging) {
                    std::cout << "SHALLOW PENETRATION - Reduced impulse\n";
                }
            }

            if (j > maxImpulse) j = maxImpulse;

            glm::vec3 normalImpulse = j * contact->normal;

            // Apply normal impulse immediately to both objects
            obj1->velocity -= obj1->inverseMass * normalImpulse;
            obj2->velocity += obj2->inverseMass * normalImpulse;

            obj1->angularVelocity -= obj1->inverseInertiaTensorWorld *
                                     glm::cross(ra, normalImpulse) * angularImpulseScale;
            obj2->angularVelocity += obj2->inverseInertiaTensorWorld *
                                     glm::cross(rb, normalImpulse) * angularImpulseScale;

            if (enableLogging) {
                std::cout << "Normal impulse scalar j: " << j << "\n";
                std::cout << "Normal impulse vector: " << glm::to_string(normalImpulse) << "\n";
                std::cout << "Obj1 velocity after impulse: " << glm::to_string(obj1->velocity)
                          << "\n";
                std::cout << "Obj2 velocity after impulse: " << glm::to_string(obj2->velocity)
                          << "\n";
                std::cout << "Obj1 angular velocity after impulse: "
                          << glm::to_string(obj1->angularVelocity) << "\n";
                std::cout << "Obj2 angular velocity after impulse: "
                          << glm::to_string(obj2->angularVelocity) << "\n";
            }

            // AGGRESSIVE VELOCITY DAMPING after impulse
            if (isRestingContact) {
                // Heavy damping for resting objects
                obj1->velocity *= restingVelocityDamping;
                obj1->angularVelocity *= restingVelocityDamping;
                obj2->velocity *= restingVelocityDamping;
                obj2->angularVelocity *= restingVelocityDamping;
            } else {
                // Moderate damping for all contacts
                obj1->velocity *= globalVelocityDamping;
                obj1->angularVelocity *= contactDamping;
                obj2->velocity *= globalVelocityDamping;
                obj2->angularVelocity *= contactDamping;
            }

            // Recalculate relative velocity after normal impulse for friction
            relativeVelocity = obj2->getVelocityAtPoint(contact->position) -
                               obj1->getVelocityAtPoint(contact->position);
            normalVelocity = glm::dot(relativeVelocity, contact->normal);

            // Friction calculation
            glm::vec3 tangentialVelocity = relativeVelocity - normalVelocity * contact->normal;
            float tangentialSpeed = glm::length(tangentialVelocity);

            if (tangentialSpeed > 1e-6f) {
                glm::vec3 tangent = tangentialVelocity / tangentialSpeed;

                // Calculate friction impulse denominator
                glm::vec3 raCrossT = glm::cross(ra, tangent);
                glm::vec3 rbCrossT = glm::cross(rb, tangent);
                glm::vec3 Iinv_raCrossT = obj1->inverseInertiaTensorWorld * raCrossT;
                glm::vec3 Iinv_rbCrossT = obj2->inverseInertiaTensorWorld * rbCrossT;

                float frictionDenominator = obj1->inverseMass + obj2->inverseMass +
                                            glm::dot(raCrossT, Iinv_raCrossT) +
                                            glm::dot(rbCrossT, Iinv_rbCrossT);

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

                    // Apply friction impulse to both objects
                    obj1->velocity -= obj1->inverseMass * frictionImpulse;
                    obj2->velocity += obj2->inverseMass * frictionImpulse;

                    obj1->angularVelocity -=
                        obj1->inverseInertiaTensorWorld * glm::cross(ra, frictionImpulse);
                    obj2->angularVelocity +=
                        obj2->inverseInertiaTensorWorld * glm::cross(rb, frictionImpulse);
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

            // Apply position correction to both objects based on their masses
            float totalInverseMass = obj1->inverseMass + obj2->inverseMass;
            if (totalInverseMass > 0.0f) {
                glm::vec3 obj1Correction =
                    -(obj1->inverseMass / totalInverseMass) * positionCorrection;
                glm::vec3 obj2Correction =
                    (obj2->inverseMass / totalInverseMass) * positionCorrection;

                if (obj1->inverseMass > 0.0f) {
                    obj1->translate(obj1Correction);
                    obj1->translateBoundingVolumes(obj1Correction);

                    // Optional: Apply small rotational correction for better contact
                    glm::vec3 angularCorrection1 =
                        obj1->inverseInertiaTensorWorld * glm::cross(ra, obj1Correction * 0.1f);
                    obj1->rotate(angularCorrection1);
                }

                if (obj2->inverseMass > 0.0f) {
                    obj2->translate(obj2Correction);
                    obj2->translateBoundingVolumes(obj2Correction);

                    // Optional: Apply small rotational correction for better contact
                    glm::vec3 angularCorrection2 =
                        obj2->inverseInertiaTensorWorld * glm::cross(rb, obj2Correction * 0.1f);
                    obj2->rotate(angularCorrection2);
                }
            }
        }
    }

    std::cout << "Final velocities after all contacts resolved:\n";
    std::cout << "Object 1 Velocity: " << glm::to_string(obj1->velocity) << "\n";
    std::cout << "Object 1 Angular Velocity: " << glm::to_string(obj1->angularVelocity) << "\n";
    std::cout << "Object 2 Velocity: " << glm::to_string(obj2->velocity) << "\n";
    std::cout << "Object 2 Angular Velocity: " << glm::to_string(obj2->angularVelocity) << "\n";
}

void ContactResolver::resolveCollisionImpulse(const ContactManifold& manifold, DynamicObject* dynamObj,
                                       float duration) {
    Sphere* dynamObjSphere = dynamObj->getBoundingSphere();

    if (manifold.contacts.empty()) return;

    const float epsilon = 0.0f;                // ZERO restitution = no bouncing
    const float minPenetrationDepth = 0.005f;  // Reduced threshold for more responsive correction
    const float frictionCoeff = 0.7f;          // Higher friction to dampen sliding
    const float velocityThreshold = 2.0f;      // Higher threshold for inelastic treatment
    const float impulseScale = 2.0f;           // Keep as-is
    const float beta = 0.25f;                  // REDUCED Baumgarte factor (was causing instability)
    const float percent = 0.4f;                // MUCH less aggressive position correction
    const float slop = 0.01f;                  // Smaller slop for tighter contact
    const float maxLinearCorrection =
        100.0f;                               // Much smaller max correction to prevent overshooting
    const float maxImpulse = 10.0f;          // Reduced max impulse
    const float angularImpulseScale = 1.f;  // Scale down angular impulse
    const float maxImpulsePerMass = 50.0f;    // Scale impulse by mass
    const float resterImpulseLimit = 0.5f;    // Very small impulses for resting objects
    const float resterVelocityLimit = 5.f;    // Consider "resting" below this speed
    const float globalVelocityDamping = 1.f;
    // Apply to all contacts
    const float restingVelocityDamping = 0.97f;  // Heavy damping for resting
    const float contactDamping = 0.98f;          // Dampen during contact

    bool enableLogging = false;

    // Process each contact individually with updated velocities
    for (const auto& contact : manifold.contacts) {
        // Recalculate velocities for each contact (important!)
        if (enableLogging) {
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
            std::cout << "Velocity at contact: " << glm::to_string(velocityAtContact) << "\n";
            std::cout << "Contact Position: " << glm::to_string(contact->position) << "\n";
            std::cout << "Contact Normal: " << glm::to_string(contact->normal) << "\n";
            std::cout << "Dynamic Object Velocity: " << glm::to_string(dynamObj->velocity) << "\n";
            std::cout << "Dynamic Object Angular Velocity: " << glm::to_string(dynamObj->angularVelocity) << "\n";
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

ResolvedConstraint ContactResolver::resolveCollisionConstraint(glm::vec3 position, glm::vec3 velocity, const ContactManifold& manifold) {

    for (auto contact : manifold.contactPoints) {
        position += contact.normal * contact.penetrationDepth;

        // remove velocity into surface
        float vn = dot(velocity, contact.normal);
        if (vn < 0)
            velocity -= vn * contact.normal;
    }

    return {position, velocity};
}