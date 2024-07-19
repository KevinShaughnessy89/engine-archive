#include "ObjectContact.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/physics/StaticObject.h"

void addContactPoint(ContactManifold& manifold, const glm::vec3& position, const glm::vec3& normal, float penetrationDepth) {
    ContactPoint* contact = new ContactPoint;
    contact->position = position;
    contact->normal = normal;
    contact->penetrationDepth = penetrationDepth;
    manifold.contacts.push_back(contact);
    manifold.numContacts++;
}

void resolveCollision(DynamicObject* bodyA, DynamicObject* bodyB, ContactManifold& manifold) {
    const float epsilon = 0.01f; // Coefficient of restitution
    const float frictionCoeff = 0.3f; // Coefficient of friction
    for (const auto& contact : manifold.contacts) {
        glm::vec3 ra = contact->position - bodyA->position;
        glm::vec3 rb = contact->position - bodyB->position;
        // linear and angular components
        glm::vec3 relativeVelocity = bodyB->getVelocityAtPoint(contact->position) -
            bodyA->getVelocityAtPoint(contact->position);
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
        float deltaVelocityPerImpulse = bodyA->inverseMass + bodyB->inverseMass + // linear component
            raCrossN * raCrossN * bodyA->inverseInertiaTensorWorld[0][0] + // rotational component for contact point 1
            rbCrossN * rbCrossN * bodyB->inverseInertiaTensorWorld[0][0]; // contact point 2
        // Calculate impulse scalar J = (1 + epsilon) * effective mass * relative velocity
        float j = -(1.0f + epsilon) * normalVelocity;
        j /= deltaVelocityPerImpulse;
        // Apply impulse dv = (J / mass) * normal (these are equations of motion)
        glm::vec3 impulse = j * contact->normal;
        bodyA->velocity -= bodyA->inverseMass * impulse;
        bodyB->velocity += bodyB->inverseMass * impulse;
        // dw = I^-1 * (ra cross Jn)
        bodyA->angularVelocity -= bodyA->inverseInertiaTensorWorld * glm::cross(ra, impulse);
        bodyB->angularVelocity += bodyB->inverseInertiaTensorWorld * glm::cross(rb, impulse);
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
            bodyA->velocity -= bodyA->inverseMass * frictionImpulse;
            bodyB->velocity += bodyB->inverseMass * frictionImpulse;
            bodyA->angularVelocity -= bodyA->inverseInertiaTensorWorld * glm::cross(ra, frictionImpulse);
            bodyB->angularVelocity += bodyB->inverseInertiaTensorWorld * glm::cross(rb, frictionImpulse);
        }
    }
    // Position correction to prevent sinking
    const float percent = 0.2f; // usually 20% to 80%
    const float slop = 0.01f; // usually 0.01 to 0.1
    glm::vec3 correction = std::max(manifold.contacts[0]->penetrationDepth - slop, 0.0f) /
        (bodyA->inverseMass + bodyB->inverseMass) * percent * manifold.contacts[0]->normal;
    bodyA->position -= bodyA->inverseMass * correction;
    bodyB->position += bodyB->inverseMass * correction;
}

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
   
void resolveCollision(DynamicObject* dynamicObj, const ContactManifold& manifold, const float duration) {
    const float epsilon = 0.001f; // Coefficient of restitution
    const float frictionCoeff = 0.3f; // Coefficient of friction
    const float velocityThreshold = 0.1f;
    const float impulseScale = 0.8f;
    const float beta = 0.04f;
    const float percent = 0.05f; // this needs to be low for the backpack but who knows how it will effect other objects
    const float slop = 0.01f; // usually 0.01 to 0.1

    for (const auto& contact : manifold.contacts) {
        // Calculate relative velocity at contact point
        glm::vec3 r = contact->position - dynamicObj->position;
        glm::vec3 velocityAtContact = dynamicObj->velocity + glm::cross(dynamicObj->angularVelocity, r);
        float normalVelocity = glm::dot(velocityAtContact, contact->normal);
        
        // Only proceed if objects are moving towards each other
        if (normalVelocity > 0)
            continue;
        
        // Calculate impulse scalar
        float rCrossN = glm::length(glm::cross(r, contact->normal));
        float impulseDenominator = dynamicObj->inverseMass +
            rCrossN * rCrossN * dynamicObj->inverseInertiaTensorWorld[0][0];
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
        dynamicObj->velocity += dynamicObj->inverseMass * impulse;
        dynamicObj->angularVelocity += dynamicObj->inverseInertiaTensorWorld * glm::cross(r, impulse);
        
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
            
        //     dynamicObj->velocity += dynamicObj->inverseMass * frictionImpulse;
        //     dynamicObj->angularVelocity += dynamicObj->inverseInertiaTensorWorld * glm::cross(r, frictionImpulse);
        // }
    }
        
    // Position correction to prevent sinking
    glm::vec3 linearCorrection(0.0f);
    glm::vec3 angularCorrection(0.0f);

    for (const auto& contact : manifold.contacts) {
        float depth = std::max(contact->penetrationDepth - slop, 0.0f);
        glm::vec3 r = contact->position - dynamicObj->position;
        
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
        if (dynamicObj->inverseMass > 0) {
            dynamicObj->translate(percent * linearCorrection);
        }
        
        // Apply angular correction
        glm::vec3 angularMove = dynamicObj->inverseInertiaTensorWorld * angularCorrection;
        dynamicObj->rotate(angularMove);
    }
}