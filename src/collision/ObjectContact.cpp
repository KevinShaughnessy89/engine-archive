#include "ObjectContact.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/physics/StaticObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/AABB.h"

bool ContactPoint::operator==(const ContactPoint& other) const {
    const float positionTolerance = 0.01f; // Adjust as needed
    const float normalTolerance = 0.005f; // Adjust as needed
    const float depthTolerance = 0.001f; // Adjust as needed

    if (this->hash() != other.hash()) {
        return false;
    }

    if (id != other.id) return false;

    bool positionClose = glm::distance(position, other.position) < positionTolerance;
    bool normalClose = glm::dot(normal, other.normal) > (1.0f - normalTolerance);
    bool depthClose = std::abs(penetrationDepth - other.penetrationDepth) < depthTolerance;

    return positionClose && normalClose && depthClose;
}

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


size_t ContactPoint::hash() const {
    // Note: This is a basic hash and might need refinement
    size_t h = std::hash<FeatureID>{}(id);
    h ^= std::hash<int>()(static_cast<int>(position.x * 100)) + 0x9e3779b9 + (h << 6) + (h >> 2);
    h ^= std::hash<int>()(static_cast<int>(position.y * 100)) + 0x9e3779b9 + (h << 6) + (h >> 2);
    h ^= std::hash<int>()(static_cast<int>(position.z * 100)) + 0x9e3779b9 + (h << 6) + (h >> 2);
    h ^= std::hash<int>()(static_cast<int>(normal.x * 100)) + 0x9e3779b9 + (h << 6) + (h >> 2);
    h ^= std::hash<int>()(static_cast<int>(normal.y * 100)) + 0x9e3779b9 + (h << 6) + (h >> 2);
    h ^= std::hash<int>()(static_cast<int>(normal.z * 100)) + 0x9e3779b9 + (h << 6) + (h >> 2);
    h ^= std::hash<int>()(static_cast<int>(penetrationDepth * 1000)) + 0x9e3779b9 + (h << 6) + (h >> 2);
    return h;
}

std::size_t ContactManifold::hash() const {
    std::size_t h1 = std::hash<std::string>{}(bodyA->UID);
    std::size_t h2 = std::hash<std::string>{}(bodyB->UID);
    return h1 ^ (h2 << 1);
}


ContactPoint::ContactPoint() {
    position = glm::vec3(0.0f);
    normal = glm::vec3(0.0f);
    penetrationDepth = 0.0f;
    frictionCoefficient = 0.0f;
    FeatureID idPtr = FeatureID::DEFAULT;
    id = &idPtr;
    numFrames = 0;
}

ContactManifold::ContactManifold() {
    int numContacts = 0;
    const int maxContacts = 4;
    PhysicsObject* bodyA = nullptr;
    PhysicsObject* bodyB = nullptr;
}

bool ContactManifold::contactsStillValid(const ContactPoint& current) {
    for (const auto& contact : contacts) {
        if (*contact == current) return true;
    }
    return false;
}

void ContactManifold::update(const CollisionResult& result) {
    std::vector<ContactPoint*> newContacts = obj1.populateContactManifold(*this, result);

    // Remove contacts that are no longer present and update existing ones
    contacts.erase(std::remove_if(contacts.begin(), contacts.end(),
        [&newContacts](ContactPoint& oldContact) {
            auto it = std::find_if(newContacts.begin(), newContacts.end(),
                [&oldContact](const ContactPoint* newContact) {
                    return oldContact == *newContact;
                });
            if (it != newContacts.end()) {
                // Update existing contact
                oldContact.position = (*it)->position;
                oldContact.normal = (*it)->normal;
                oldContact.penetrationDepth = (*it)->penetrationDepth;
                oldContact.numFrames++;
                // Mark this new contact as processed
                newContacts.erase(it);
                return false; // Keep this contact
            }
            manifold.numContacts--;
            return true; // Remove this contact
        }), contacts.end());

    // Add remaining new contacts
    for (const auto& newContact : newContacts) {
        if (manifold.numContacts < manifold.maxContacts) {
            contacts.push_back(*newContact);
            manifold.numContacts++;
        }
    }
}

void addContactPoint(ContactManifold& manifold, const glm::vec3& position, const glm::vec3& normal, float penetrationDepth,
                    Shape* boundingVolume) {
    if (manifold.numContacts < manifold.maxContacts) {
        ContactPoint* contact = new ContactPoint;
        contact->position = position;
        contact->normal = normal;
        contact->penetrationDepth = penetrationDepth;
        contact->id = boundingVolume->getFeatureID(position);
        manifold.contacts.push_back(contact);
        manifold.numContacts++;
    }
}

glm::vec3 calculateMomentArm(const ContactManifold& manifold. DynamicObject* object) {
    switch(manifold.contacts.size()) {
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

glm::vec3 calculateSingleContactMomentArm(const ContactManifold& manifold, DynamicObject* object) {
    const auto& contact = manifold.contacts[0];
    glm::vec3 furthestCorner = object->getBoundingVolume()->getFurthestVertex(contact->position);
    return furthestCorner - contact->position;
}

glm::vec3 calculateTwoContactMomentArm(const ContactManifold& manifold, DynamicObject* object) {
    const auto& contact1 = manifold.contacts[0];
    const auto& contact2 = manifold.contacts[1];

    glm::vec3 averageNormal = glm::normalize(contact1->normal + contact2->normal);
    glm::vec3 oppositeEdgeCenter = object->getBoundingVolume()->getOppositeEdgeCenter(contact1->position, contact2->position, averageNormal);
    glm::vec3 contactEdgeCenter = (contact1->position + contact2->position) / 2.0f;
    glm::vec3 momentArm = oppositeEdgeCenter - contactEdgeCenter;
    if (glm::dot(momentArm, averageNormal) < 0) {
        momentArm = -momentArm;
    }

    return momentArm;
}

glm::vec3 calculateThreeContactMomentArm(const ContactManifold& manifold, DynamicObject* object) {
    const auto& contact1 = manifold.contacts[0];
    const auto& contact2 = manifold.contacts[1];
    const auto& contact3 = manifold.contacts[2];

    // Calculate the center of the contact triangle
    glm::vec3 centerOfContactTriangle = (contact1->position + contact2->position + contact3->position) / 3.0f;

    // Find the corner of the object furthest from the center of the contact triangle
    std::vector<int> furthestVertices = object->getBoundingVolume()->getFurthestVertices(centerOfContactTriangle);
    
    float maxAlignment = -std::numeric_limits<float>::max();
    int chosenCorner = furthestVertices[0];  // Default to first corner if no better option found

    for (int cornerIndex : furthestVertices) {
        glm::vec3 cornerVector = glm::normalize(object->boundingVolume->getVertexAtIndex(cornerIndex) - point);
        float alignment = glm::dot(cornerVector, glm::normalize(object->velocity));
        if (alignment > maxAlignment) {
            maxAlignment = alignment;
            chosenCorner = cornerIndex;
        }
    }

    glm::vec3 averageNormal = glm::normalize(contact1->normal + contact2->normal + contact3->normal);
    glm::vec3 momentArm = object->getVertexAtIndex(chosenCorner) - centerOfContactTriangle;
    if (glm::dot(momentArm, averageNormal) < 0) {
        momentArm = -momentArm;
    }

    return momentArm;
}

glm::vec3 calculateMultiContactMomentArm(const ContactManifold& manifold, DynamicObject* object) {
    // For 4 or more contacts, we'll look for the non-contact corner with the highest velocity
    glm::vec3 highestVelocityCorner;
    float maxVelocity = 0.0f;

    for (int i = 0; i < object->boundingVolume->getVertexCount(); i++) {
        glm::vec3 corner = object->boundingVolume->getVertexAtIndex(i);
        if (!isCornerInContact(corner, manifold)) {
            glm::vec3 r = corner - object->position;
            glm::vec3 cornerVelocity = object->velocity + glm::cross(object->angularVelocity, r);
            float velocityMagnitude = glm::length(cornerVelocity);

            if (velocityMagnitude > maxVelocity) {
                maxVelocity = velocityMagnitude;
                highestVelocityCorner = corner;
            }
        }
    }

    // If we found a non-contact corner, calculate moment arm to the nearest contact point
    if (maxVelocity > 0.0f) {
        glm::vec3 nearestContactPoint = findNearestContactPoint(highestVelocityCorner, manifold)
        return highestVelocityCorner - nearestContactPoint;
    }

    // If all corners are in contact or stationary, return zero vector (no rotation)
    return glm::vec3(0.0f);
}

// Helper functions

bool isCornerInContact(const glm::vec3& corner, const ContactManifold& manifold) {
    for (const auto& contact : manifold.contacts) {
        if (glm::distance(corner, contact->position) < Config::EPSILON) {
            return true;
        }
    }
    return false;
}

glm::vec3 findNearestContactPoint(const glm::vec3& point, const ContactManifold& manifold) {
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

void resolveDDCollision(ContactManifold& manifold) {
    const float epsilon = 0.01f; // Coefficient of restitution
    const float frictionCoeff = 0.3f; // Coefficient of friction
    const ContactPoint* contact = manifold.constacts[0];
    glm::vec3 ra = contact->position - manifold.bodyA->position;
    glm::vec3 rb = contact->position - manifold.bodyB->position;
    // linear and angular components
    glm::vec3 relativeVelocity = manifold.bodyB->getVelocityAtPoint(contact->position) -
        manifold.bodyA->getVelocityAtPoint(contact->position);
    float normalVelocity = glm::dot(relativeVelocity, contact->normal);
    // Skip if objects are separating
    if (normalVelocity > 0)
        continue;
    //(r × n) · (I^-1 * (r × n)) https://physics.stackexchange.com/questions/350658/calculate-force-between-rotating-objects
    // lever arm
    float raCrossN = glm::length(glm::cross(ra, contact->normal));
    float rbCrossN = glm::length(glm::cross(rb, contact->normal));
    /*This term is analogous to a component of the moment of inertia. Recall that for a point mass,
    the moment of inertia is mr^2, where r is the distance from the axis of rotation.*/
    // effective mass of the system accounting for rotational inertia (scaling factor for change in velocity)
    float deltaVelocityPerImpulse = manifold.bodyA->inverseMass + manifold.bodyB->inverseMass + // linear component
        raCrossN * raCrossN * manifold.bodyA->inverseInertiaTensorWorld[0][0] + // rotational component for contact point 1
        rbCrossN * rbCrossN * manifold.bodyB->inverseInertiaTensorWorld[0][0]; // contact point 2
    // Calculate impulse scalar J = (1 + epsilon) * effective mass * relative velocity
    float j = -(1.0f + epsilon) * normalVelocity;
    j /= deltaVelocityPerImpulse;
    // Apply impulse dv = (J / mass) * normal (these are equations of motion)
    glm::vec3 impulse = j * contact->normal;
    manifold.bodyA->velocity -= manifold.bodyA->inverseMass * impulse;
    manifold.bodyB->velocity += manifold.bodyB->inverseMass * impulse;
    // dw = I^-1 * (ra cross Jn)
    manifold.bodyA->angularVelocity -= manifold.bodyA->inverseInertiaTensorWorld * glm::cross(ra, impulse);
    manifold.bodyB->angularVelocity += manifold.bodyB->inverseInertiaTensorWorld * glm::cross(rb, impulse);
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
            manifold.bodyA->velocity -= manifold.bodyA->inverseMass * frictionImpulse;
            manifold.bodyB->velocity += manifold.bodyB->inverseMass * frictionImpulse;
            manifold.bodyA->angularVelocity -= manifold.bodyA->inverseInertiaTensorWorld * glm::cross(ra, frictionImpulse);
            manifold.bodyB->angularVelocity += manifold.bodyB->inverseInertiaTensorWorld * glm::cross(rb, frictionImpulse);
    }
    // Position correction to prevent sinking
    const float percent = 0.2f; // usually 20% to 80%
    const float slop = 0.01f; // usually 0.01 to 0.1
    glm::vec3 correction = std::max(manifold.contacts[0]->penetrationDepth - slop, 0.0f) /
        (manifold.bodyA->inverseMass + manifold.bodyB->inverseMass) * percent * manifold.contacts[0]->normal;
    manifold.bodyA->position -= manifold.bodyA->inverseMass * correction;
    manifold.bodyB->position += manifold.bodyB->inverseMass * correction;
}

void resolveDSCollision(const ContactManifold& manifold, const float duration) {
    const float epsilon = 0.001f; // Coefficient of restitution
    const float frictionCoeff = 0.3f; // Coefficient of friction
    const float velocityThreshold = 0.1f;
    const float impulseScale = 0.8f;
    const float beta = 0.04f;
    const float percent = 0.05f; // this needs to be low for the backpack but who knows how it will effect other objects
    const float slop = 0.01f; // usually 0.01 to 0.1

    for (const auto& contact : manifold.contacts) {
        // Calculate relative velocity at contact point
        glm::vec3 r = calculateMomentArm(manifold, bodyA);
        glm::vec3 velocityAtContact = manifold.bodyA->velocity + glm::cross(manifold.bodyA->angularVelocity, r);
        float normalVelocity = glm::dot(velocityAtContact, contact->normal);
        
        // Only proceed if objects are moving towards each other
        if (normalVelocity > 0)
            continue;
        
        // Calculate impulse scalar
        float rCrossN = glm::length(glm::cross(r, contact->normal));
        float impulseDenominator = manifold.bodyA->inverseMass +
            rCrossN * rCrossN * manifold.bodyA->inverseInertiaTensorWorld[0][0];
        // treat as inelastic at low velocities to reduce bounce
        float j = 0.0f;
        if (std::abs(normalVelocity) < velocityThreshold) {
            j =  -normalVelocity / impulseDenominator + (beta / duration) *
                    std::max(contact->penetrationDepth - slop, 0.0f); // Baumgarte stabilization
        } else
            j = -(1.0f + epsilon) * normalVelocity / impulseDenominator + (beta / duration) *
                    std::max(contact->penetrationDepth - slop, 0.0f); // Baumgarte stabilization
        
        // Apply impulse
        glm::vec3 impulse = j * contact->normal * impulseScale;
        manifold.bodyA->velocity += manifold.bodyA->inverseMass * impulse;
        manifold.bodyA->angularVelocity += manifold.bodyA->inverseInertiaTensorWorld * glm::cross(r, impulse);
        
        // // Friction impulse
        // glm::vec3 tangent = velocityAtContact - (glm::dot(velocityAtContact, contact->normal) * contact->normal);
        // if (glm::length2(tangent) > 0.0001f && glm::length(velocityAtContact) > 0.0001f) {
        //     tangent = glm::normalize(tangent);
        //     float jt = -glm::dot(velocityAtContact, tangent) / impulseDenominator;
            
        //     // Clamp friction impulse
        //     glm::vec3 frictionImpulse;
        //     if (std::abs(jt) < j * frictionCoeff)
        //         frictionImpulse = jt * tangent;
        //     else
        //         frictionImpulse = -j * frictionCoeff * tangent;
            
        //     manifold.bodyA->velocity += dynamicObj->inverseMass * frictionImpulse;
        //     manifold.bodyA->angularVelocity += dynamicObj->inverseInertiaTensorWorld * glm::cross(r, frictionImpulse);
        // }
    }
    
    // Position correction to prevent sinking
    glm::vec3 linearCorrection(0.0f);
    glm::vec3 angularCorrection(0.0f);

    for (const auto& contact : manifold.contacts) {
        float depth = std::max(contact->penetrationDepth - slop, 0.0f);
        glm::vec3 r = contact->position - manifold.bodyA->position;
        
        // Calculate linear and angular corrections
        glm::vec3 correction = depth * contact->normal;
        linearCorrection += correction;
        angularCorrection += glm::cross(r, correction);
    }

    if (!manifold.contacts.empty()) {
        float numContacts = float(manifold.contacts.size());
        linearCorrection /= numContacts;
        angularCorrection /= numContacts;
        
        float maxCorrection = 0.2f; // Adjust as needed
        linearCorrection = glm::clamp(linearCorrection, -maxCorrection, maxCorrection);

        // Apply linear correction
        if (manifold.bodyA->inverseMass > 0) {
            manifold.bodyA->translate(percent * linearCorrection);
        }
        
        // Apply angular correction
        glm::vec3 angularMove = manifold.bodyA->inverseInertiaTensorWorld * angularCorrection;
        manifold.bodyA->rotate(angularMove);
    }
}