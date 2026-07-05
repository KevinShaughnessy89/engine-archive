#include "ContactResolver.hpp"

#include "collision/CollisionManager.hpp"
#include "collision/ContactManifold.hpp"
#include "components/physics/PhysicsComponents.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"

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

float ContactResolver::calculateContactWeight(ContactPoint contact, float duration) {
    int index = contact.numFrames;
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

bool ContactResolver::isCornerInContact(const glm::vec3& corner, const ContactManifold& manifold) {
    for (const auto& contact : manifold.contacts) {
        if (glm::distance(corner, contact.position) < Config::EPSILON) {
            return true;
        }
    }
    return false;
}

glm::vec3 ContactResolver::findNearestContactPoint(const glm::vec3& point,
                                                   const ContactManifold& manifold) {
    glm::vec3 nearestPoint = manifold.contacts[0].position;
    float minDistance = glm::distance(point, nearestPoint);

    for (size_t i = 1; i < manifold.contacts.size(); ++i) {
        float distance = glm::distance(point, manifold.contacts[i].position);
        if (distance < minDistance) {
            minDistance = distance;
            nearestPoint = manifold.contacts[i].position;
        }
    }

    return nearestPoint;
}

glm::vec3 getVelocityAtPoint(const glm::vec3& vel, const glm::vec3& angularVelocity,
                             const glm::vec3& pos, const glm::vec3& point) {
    return vel + glm::cross(vel, point - pos);
}

void ContactResolver::resolveCollisionImpulse(const ContactManifold& manifold, const float duration,
                                              entt::entity object1, entt::entity object2) {
    if (manifold.contacts.empty()) {
        return;
    }

    if (!Registry.try_get<Position>(object1))  // not a physics object, just a collider
        return resolveCollisionImpulse(manifold, duration, object2);
    if (!Registry.try_get<Position>(object1))
        return resolveCollisionImpulse(manifold, duration, object1);

    // --- Retrieve components from ECS registry ---
    auto& pos1 = Registry.get<Position>(object1);
    auto& pos2 = Registry.get<Position>(object2);
    auto& vel1 = Registry.get<Velocity>(object1);
    auto& vel2 = Registry.get<Velocity>(object2);
    auto& invMass1 = Registry.get<InverseMass>(object1);
    auto& invMass2 = Registry.get<InverseMass>(object2);
    auto& inertia1 = Registry.get<Inertia>(object1);
    auto& inertia2 = Registry.get<Inertia>(object2);
    auto& orient1 = Registry.get<Orientation>(object1);
    auto& orient2 = Registry.get<Orientation>(object2);

    // Helper: replaces obj->getVelocityAtPoint(p)
    // = linear + cross(angular, r)  where r = p - position
    auto velocityAtPoint = [](const Velocity& vel, const Position& pos, const glm::vec3& point) {
        glm::vec3 r = point - pos.current;
        return vel.linear + glm::cross(vel.angular, r);
    };

    const float epsilon = 0.0f;
    const float minPenetrationDepth = 0.005f;
    const float frictionCoeff = 0.2f;
    const float velocityThreshold = 2.0f;
    const float impulseScale = 2.0f;
    const float beta = 0.25f;
    const float percent = 0.4f;
    const float slop = 0.01f;
    const float maxLinearCorrection = 100.0f;
    const float maxImpulse = 20.0f;
    const float angularImpulseScale = 200.f;
    const float maxImpulsePerMass = 50.0f;
    const float resterImpulseLimit = 0.5f;
    const float resterVelocityLimit = 5.f;
    const float globalVelocityDamping = 1.f;
    const float restingVelocityDamping = 0.97f;
    const float contactDamping = 0.98f;

    bool enableLogging = false;

    if (enableLogging) {
        int movingAwayCount = 0;
        int shallowCount = 0;
        float maxPenetration = 0.0f;

        for (const auto& contact : manifold.contacts) {
            glm::vec3 relativeVelocity = velocityAtPoint(vel2, pos2, contact.position) -
                                         velocityAtPoint(vel1, pos1, contact.position);
            float normalVelocity = glm::dot(relativeVelocity, contact.normal);
            if (normalVelocity > 0.0f) movingAwayCount++;
            if (contact.penetrationDepth <= slop) shallowCount++;
            maxPenetration = std::max(maxPenetration, contact.penetrationDepth);
        }
    }

    for (const auto& contact : manifold.contacts) {
        glm::vec3 ra = contact.position - pos1.current;
        glm::vec3 rb = contact.position - pos2.current;

        glm::vec3 relativeVelocity = velocityAtPoint(vel2, pos2, contact.position) -
                                     velocityAtPoint(vel1, pos1, contact.position);
        float normalVelocity = glm::dot(relativeVelocity, contact.normal);

        bool needsPositionCorrection = contact.penetrationDepth > slop;
        bool needsVelocityResolution = normalVelocity <= 0.0f;

        if (enableLogging) {
            std::cout << "Contact position: " << glm::to_string(contact.position) << "\n";
            std::cout << "Contact normal: " << glm::to_string(contact.normal) << "\n";
            std::cout << "Penetration depth: " << contact.penetrationDepth << "\n";
            std::cout << "Normal velocity: " << normalVelocity << "\n";
        }

        if (needsVelocityResolution) {
            glm::vec3 raCrossN = glm::cross(ra, contact.normal);
            glm::vec3 rbCrossN = glm::cross(rb, contact.normal);
            glm::vec3 Iinv_raCrossN = inertia1.inverseInertiaTensorWorld * raCrossN;
            glm::vec3 Iinv_rbCrossN = inertia2.inverseInertiaTensorWorld * rbCrossN;

            float impulseDenominator = invMass1.value + invMass2.value +
                                       glm::dot(raCrossN, Iinv_raCrossN) +
                                       glm::dot(rbCrossN, Iinv_rbCrossN);

            if (impulseDenominator < 1e-6f) continue;

            float baumgarte = (beta / duration) * std::max(contact.penetrationDepth - slop, 0.0f);

            float j = 0.0f;
            if (std::abs(normalVelocity) < velocityThreshold) {
                j = (-normalVelocity + baumgarte) / impulseDenominator;
            } else {
                j = (-(1.0f + epsilon) * normalVelocity + baumgarte) / impulseDenominator;
            }

            float combinedVelocity = (glm::length(vel1.linear) + glm::length(vel2.linear)) * 0.5f;
            bool isRestingContact = (std::abs(normalVelocity) < resterVelocityLimit &&
                                     combinedVelocity < resterVelocityLimit);

            if (isRestingContact) {
                float combinedInverseMass = invMass1.value + invMass2.value;
                j = std::min(j, resterImpulseLimit / combinedInverseMass);

                if (enableLogging) {
                    std::cout << "RESTING CONTACT - Limited impulse to: " << j << "\n";
                }
            } else {
                float combinedInverseMass = invMass1.value + invMass2.value;
                float massScaledLimit = maxImpulsePerMass / combinedInverseMass;
                j = std::min(j, massScaledLimit);
            }

            j = std::max(j, 0.0f);

            if (contact.penetrationDepth < slop * 2.0f &&
                j > resterImpulseLimit / (invMass1.value + invMass2.value)) {
                j = resterImpulseLimit / (invMass1.value + invMass2.value);
                if (enableLogging) {
                    std::cout << "SHALLOW PENETRATION - Reduced impulse\n";
                }
            }

            if (j > maxImpulse) j = maxImpulse;

            glm::vec3 normalImpulse = j * contact.normal;

            vel1.linear -= invMass1.value * normalImpulse;
            vel2.linear += invMass2.value * normalImpulse;

            vel1.angular -= inertia1.inverseInertiaTensorWorld * glm::cross(ra, normalImpulse) *
                            angularImpulseScale;
            vel2.angular += inertia2.inverseInertiaTensorWorld * glm::cross(rb, normalImpulse) *
                            angularImpulseScale;

            if (enableLogging) {
                std::cout << "Normal impulse scalar j: " << j << "\n";
                std::cout << "Normal impulse vector: " << glm::to_string(normalImpulse) << "\n";
                std::cout << "Obj1 velocity after impulse: " << glm::to_string(vel1.linear) << "\n";
                std::cout << "Obj2 velocity after impulse: " << glm::to_string(vel2.linear) << "\n";
                std::cout << "Obj1 angular velocity after impulse: " << glm::to_string(vel1.angular)
                          << "\n";
                std::cout << "Obj2 angular velocity after impulse: " << glm::to_string(vel2.angular)
                          << "\n";
            }

            if (isRestingContact) {
                vel1.linear *= restingVelocityDamping;
                vel1.angular *= restingVelocityDamping;
                vel2.linear *= restingVelocityDamping;
                vel2.angular *= restingVelocityDamping;
            } else {
                vel1.linear *= globalVelocityDamping;
                vel1.angular *= contactDamping;
                vel2.linear *= globalVelocityDamping;
                vel2.angular *= contactDamping;
            }

            // Recalculate relative velocity after normal impulse for friction
            relativeVelocity = velocityAtPoint(vel2, pos2, contact.position) -
                               velocityAtPoint(vel1, pos1, contact.position);
            normalVelocity = glm::dot(relativeVelocity, contact.normal);

            glm::vec3 tangentialVelocity = relativeVelocity - normalVelocity * contact.normal;
            float tangentialSpeed = glm::length(tangentialVelocity);

            if (tangentialSpeed > 1e-6f) {
                glm::vec3 tangent = tangentialVelocity / tangentialSpeed;

                glm::vec3 raCrossT = glm::cross(ra, tangent);
                glm::vec3 rbCrossT = glm::cross(rb, tangent);
                glm::vec3 Iinv_raCrossT = inertia1.inverseInertiaTensorWorld * raCrossT;
                glm::vec3 Iinv_rbCrossT = inertia2.inverseInertiaTensorWorld * rbCrossT;

                float frictionDenominator = invMass1.value + invMass2.value +
                                            glm::dot(raCrossT, Iinv_raCrossT) +
                                            glm::dot(rbCrossT, Iinv_rbCrossT);

                if (frictionDenominator > 1e-6f) {
                    float jt = -tangentialSpeed / frictionDenominator;

                    float maxFriction = frictionCoeff * j;
                    jt = glm::clamp(jt, -maxFriction, maxFriction);

                    glm::vec3 frictionImpulse = jt * tangent;

                    if (enableLogging) {
                        std::cout << "Friction tangent: " << glm::to_string(tangent) << "\n";
                        std::cout << "Friction scalar jt: " << jt << "\n";
                        std::cout << "Friction impulse: " << glm::to_string(frictionImpulse)
                                  << "\n";
                    }

                    vel1.linear -= invMass1.value * frictionImpulse;
                    vel2.linear += invMass2.value * frictionImpulse;

                    vel1.angular -=
                        inertia1.inverseInertiaTensorWorld * glm::cross(ra, frictionImpulse);
                    vel2.angular +=
                        inertia2.inverseInertiaTensorWorld * glm::cross(rb, frictionImpulse);
                }
            }
        }

        if (needsPositionCorrection) {
            float correctionMagnitude = percent * (contact.penetrationDepth - slop);
            glm::vec3 positionCorrection = correctionMagnitude * contact.normal;

            if (glm::length(positionCorrection) > maxLinearCorrection) {
                positionCorrection = glm::normalize(positionCorrection) * maxLinearCorrection;
            }

            if (enableLogging) {
                std::cout << "Position correction: " << glm::to_string(positionCorrection) << "\n";
            }

            float totalInverseMass = invMass1.value + invMass2.value;
            if (totalInverseMass > 0.0f) {
                glm::vec3 obj1Correction =
                    -(invMass1.value / totalInverseMass) * positionCorrection;
                glm::vec3 obj2Correction = (invMass2.value / totalInverseMass) * positionCorrection;

                if (invMass1.value > 0.0f) {
                    pos1.current += obj1Correction;
                    if (invMass1.value > 0.0f) {
                        pos1.current += obj1Correction;

                        glm::vec3 angularCorrection1 = inertia1.inverseInertiaTensorWorld *
                                                       glm::cross(ra, obj1Correction * 0.1f);
                        float angle1 = glm::length(angularCorrection1);
                        if (angle1 > 1e-6f) {
                            glm::vec3 axis1 = angularCorrection1 / angle1;
                            glm::mat3 rot1 = glm::mat3(glm::rotate(glm::mat4(1.0f), angle1, axis1));
                            orient1.rotationMatrix = rot1 * orient1.rotationMatrix;
                        }
                    }

                    if (invMass2.value > 0.0f) {
                        pos2.current += obj2Correction;

                        glm::vec3 angularCorrection2 = inertia2.inverseInertiaTensorWorld *
                                                       glm::cross(rb, obj2Correction * 0.1f);
                        float angle2 = glm::length(angularCorrection2);
                        if (angle2 > 1e-6f) {
                            glm::vec3 axis2 = angularCorrection2 / angle2;
                            glm::mat3 rot2 = glm::mat3(glm::rotate(glm::mat4(1.0f), angle2, axis2));
                            orient2.rotationMatrix = rot2 * orient2.rotationMatrix;
                        }
                    }
                }
            }
        }
    }
}

void ContactResolver::resolveCollisionImpulse(const ContactManifold& manifold, float duration,
                                              entt::entity object) {
    if (manifold.contacts.empty()) return;

    // --- Retrieve components from ECS registry ---
    auto& pos = Registry.get<Position>(object);
    auto& vel = Registry.get<Velocity>(object);
    auto& invMass = Registry.get<InverseMass>(object);
    auto& inertia = Registry.get<Inertia>(object);
    auto& orient = Registry.get<Orientation>(object);

    const float epsilon = 0.0f;
    const float minPenetrationDepth = 0.005f;
    const float frictionCoeff = 1.f;
    const float velocityThreshold = 2.0f;
    const float impulseScale = 2.0f;
    const float beta = 0.25f;
    const float percent = 0.4f;
    const float slop = 0.01f;
    const float maxLinearCorrection = 100.0f;
    const float maxImpulse = 10.0f;
    const float angularImpulseScale = 1.f;
    const float maxImpulsePerMass = 50.0f;
    const float resterImpulseLimit = 0.5f;
    const float resterVelocityLimit = 5.f;
    const float globalVelocityDamping = 1.f;
    const float contactDamping = 0.98f;
    const float restLinearVelocitySleep = 0.03f;
    const float restAngularVelocitySleep = 0.03f;

    bool enableLogging = false;

    for (const auto& contact : manifold.contacts) {
        if (enableLogging) {
            std::cout << "===============================\n";
            std::cout << "Dynamic-Static Contact Resolution:\n";
        }

        glm::vec3 r = contact.position - pos.current;
        glm::vec3 velocityAtContact = vel.linear + glm::cross(vel.angular, r);
        float normalVelocity = glm::dot(velocityAtContact, contact.normal);

        bool needsPositionCorrection = contact.penetrationDepth > slop;
        bool needsVelocityResolution = normalVelocity <= 0.0f;

        if (enableLogging) {
            std::cout << "Contact position: " << glm::to_string(contact.position) << "\n";
            std::cout << "Contact normal: " << glm::to_string(contact.normal) << "\n";
            std::cout << "Penetration depth: " << contact.penetrationDepth << "\n";
            std::cout << "Normal velocity: " << normalVelocity << "\n";
            std::cout << "Velocity at contact: " << glm::to_string(velocityAtContact) << "\n";
            std::cout << "Dynamic Object Velocity: " << glm::to_string(vel.linear) << "\n";
            std::cout << "Dynamic Object Angular Velocity: " << glm::to_string(vel.angular) << "\n";
        }

        if (needsVelocityResolution) {
            glm::vec3 rCrossN = glm::cross(r, contact.normal);
            glm::vec3 Iinv_rCrossN = inertia.inverseInertiaTensorWorld * rCrossN;
            float impulseDenominator = invMass.value + glm::dot(rCrossN, Iinv_rCrossN);

            if (impulseDenominator < 1e-6f) continue;

            bool isRestingContact = (std::abs(normalVelocity) < resterVelocityLimit &&
                                     glm::length(vel.linear) < resterVelocityLimit);

            // Baumgarte bias resolves penetration through velocity; the needsPositionCorrection
            // block below already resolves the same penetration positionally. Applying both to a
            // resting contact means gravity's per-tick re-penetration keeps re-injecting a velocity
            // kick every frame, which is what shows up as the object never fully settling. Only use
            // the velocity bias for non-resting contacts, where fast position correction matters.
            float baumgarte =
                isRestingContact
                    ? 0.0f
                    : (beta / duration) * std::max(contact.penetrationDepth - slop, 0.0f);

            float j = 0.0f;
            if (std::abs(normalVelocity) < velocityThreshold) {
                j = (-normalVelocity + baumgarte) / impulseDenominator;
            } else {
                j = (-(1.0f + epsilon) * normalVelocity + baumgarte) / impulseDenominator;
            }

            j = std::max(j, 0.0f);
            float massScaledLimit = maxImpulsePerMass / invMass.value;

            // The resting/shallow-penetration caps below intentionally neuter the normal impulse to
            // keep resting contacts from popping. Friction's Coulomb limit needs to be sized off
            // how much normal force is actually being generated, not that neutered value —
            // otherwise an object that's merely "resting-ish" (anything under resterVelocityLimit)
            // gets its friction budget capped far below what's needed to arrest gravity's
            // tangential component, and it never stops creeping downslope.
            float physicalNormalImpulse = std::min(std::min(j, massScaledLimit), maxImpulse);

            if (isRestingContact) {
                j = std::min(j, resterImpulseLimit / invMass.value);

                if (enableLogging) {
                    std::cout << "RESTING CONTACT - Limited impulse to: " << j << "\n";
                }
            } else {
                j = std::min(j, massScaledLimit);
            }

            j = std::max(j, 0.0f);

            if (contact.penetrationDepth < slop * 2.0f && j > resterImpulseLimit / invMass.value) {
                j = resterImpulseLimit / invMass.value;
                if (enableLogging) {
                    std::cout << "SHALLOW PENETRATION - Reduced impulse\n";
                }
            }

            if (j > maxImpulse) j = maxImpulse;

            glm::vec3 normalImpulse = j * contact.normal;

            vel.linear += invMass.value * normalImpulse;
            vel.angular += inertia.inverseInertiaTensorWorld * glm::cross(r, normalImpulse) *
                           angularImpulseScale;

            if (enableLogging) {
                std::cout << "Normal impulse scalar j: " << j << "\n";
                std::cout << "Normal impulse vector: " << glm::to_string(normalImpulse) << "\n";
                std::cout << "Velocity after impulse: " << glm::to_string(vel.linear) << "\n";
                std::cout << "Angular velocity after impulse: " << glm::to_string(vel.angular)
                          << "\n";
            }

            if (isRestingContact) {
                // No blanket multiplicative damping here: it would decay the whole velocity vector
                // (including the downhill/tangential component) every contact tick regardless of
                // slope or frictionCoefficient, fighting the physically-modeled friction impulse
                // above and stopping objects on slopes they should keep sliding/rolling down. The
                // friction impulse is the only thing that should decide whether tangential motion
                // is arrested. Snap true near-zero residue to exact rest so it doesn't linger
                // forever.
                if (glm::length(vel.linear) < restLinearVelocitySleep) {
                    vel.linear = glm::vec3(0.0f);
                }
                if (glm::length(vel.angular) < restAngularVelocitySleep) {
                    vel.angular = glm::vec3(0.0f);
                }
            } else {
                vel.linear *= globalVelocityDamping;
                vel.angular *= contactDamping;
            }

            // Recalculate velocity after normal impulse for friction
            velocityAtContact = vel.linear + glm::cross(vel.angular, r);
            normalVelocity = glm::dot(velocityAtContact, contact.normal);

            glm::vec3 tangentialVelocity = velocityAtContact - normalVelocity * contact.normal;
            float tangentialSpeed = glm::length(tangentialVelocity);

            if (tangentialSpeed > 1e-6f) {
                glm::vec3 tangent = tangentialVelocity / tangentialSpeed;
                glm::vec3 rCrossT = glm::cross(r, tangent);
                glm::vec3 Iinv_rCrossT = inertia.inverseInertiaTensorWorld * rCrossT;
                float frictionDenominator = invMass.value + glm::dot(rCrossT, Iinv_rCrossT);

                if (frictionDenominator > 1e-6f) {
                    float jt = -tangentialSpeed / frictionDenominator;

                    float maxFriction = frictionCoeff * physicalNormalImpulse;
                    jt = glm::clamp(jt, -maxFriction, maxFriction);

                    glm::vec3 frictionImpulse = jt * tangent;

                    if (enableLogging) {
                        std::cout << "Friction tangent: " << glm::to_string(tangent) << "\n";
                        std::cout << "Friction scalar jt: " << jt << "\n";
                        std::cout << "Friction impulse: " << glm::to_string(frictionImpulse)
                                  << "\n";
                    }

                    vel.linear += invMass.value * frictionImpulse;
                    vel.angular +=
                        inertia.inverseInertiaTensorWorld * glm::cross(r, frictionImpulse);
                }
            }
        }

        if (needsPositionCorrection) {
            float correctionMagnitude = percent * (contact.penetrationDepth - slop);
            glm::vec3 positionCorrection = correctionMagnitude * contact.normal;

            if (glm::length(positionCorrection) > maxLinearCorrection) {
                positionCorrection = glm::normalize(positionCorrection) * maxLinearCorrection;
            }

            if (enableLogging) {
                std::cout << "Position correction: " << glm::to_string(positionCorrection) << "\n";
            }

            if (invMass.value > 0.0f) {
                pos.current += positionCorrection;

                glm::vec3 angularCorrection =
                    inertia.inverseInertiaTensorWorld * glm::cross(r, positionCorrection * 0.1f);
                float angle = glm::length(angularCorrection);
                if (angle > 1e-6f) {
                    glm::vec3 axis = angularCorrection / angle;
                    glm::mat3 rot = glm::mat3(glm::rotate(glm::mat4(1.0f), angle, axis));
                    orient.rotationMatrix = rot * orient.rotationMatrix;
                }
            }
        }
    }
}