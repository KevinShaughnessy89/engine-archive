#include "core/PrecompiledHeader.hpp"
#include "DynamicObject.hpp"

#include "PhysicsPropertiesCalculator.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "rendering/Model.hpp"

void DynamicObject::initFieldsDefault() {
    this->inverseMass = 1.0f;
    this->inertiaTensorLocal = glm::mat3(1.0f);
    this->inverseInertiaTensorLocal = glm::mat3(1.0f);
    this->inverseInertiaTensorWorld = glm::mat3(1.0f);
    this->angularPosition = glm::vec3(0.0f);
    this->velocity = glm::vec3(0.0f, 0.0f, 0.0f);
    this->angularVelocity = glm::vec3(0.0f);
    this->acceleration = glm::vec3(0.0f, 0.0f, 0.0f);
    this->angularAccleration = glm::vec3(0.0f);
    this->forceAcc = glm::vec3(0.0f, 0.0f, 0.0f);
    this->localTorqueAcc = glm::vec3(0.0f);
    this->worldTorqueAcc = glm::vec3(0.0f);
    this->linearDamping = 0.6f;
    this->angularDamping = 0.6f;
}

DynamicObject::DynamicObject() : PhysicsObject() {
    initFieldsDefault();
}

DynamicObject::DynamicObject(std::string UID, Model* model, glm::vec3 position,
                             CollisionType boundingVolume)
    : PhysicsObject(UID, position, model, boundingVolume) {
    initFieldsDefault();
    setPropertiesCalcBV();
    PhysicsProperties properties = getBaseProperties();
    this->inertiaTensorLocal = properties.inertiaTensor;
    this->inverseInertiaTensorLocal = getInverseInertiaTensorLocal(this->inertiaTensorLocal);
    this->inverseInertiaTensorWorld = getInverseInertiaTensorWorld(this->inertiaTensorLocal);
    this->principleAxes = properties.principleAxes;
    this->centroid = properties.centroid;
}

void DynamicObject::updateIitw() {
    this->inverseInertiaTensorWorld =
        rotationMatrix * this->inverseInertiaTensorLocal * glm::transpose(rotationMatrix);
}

glm::vec3 DynamicObject::localToWorldPoint(glm::vec3 localPoint) {
    return glm::vec3(model->modelMatrix * glm::vec4(localPoint, 1.0f));
}

glm::vec3 DynamicObject::localToWorldVector(glm::vec3 localVector) {
    return rotationMatrix * localVector;
}

glm::vec3 DynamicObject::worldToLocalPoint(glm::vec3 worldPoint) {
    return glm::vec3(glm::inverse(model->modelMatrix) * glm::vec4(worldPoint, 1.0f));
}

glm::vec3 DynamicObject::worldToLocalVector(glm::vec3 worldVector) {
    return glm::transpose(rotationMatrix) * worldVector;
}

glm::vec3 DynamicObject::getVelocityAtPoint(const glm::vec3& point) const {
    return this->velocity + glm::cross(this->angularVelocity, point - this->position);
}

void DynamicObject::addForce(const glm::vec3& force) {
    forceAcc += force;
    forceApplied = true;
}

// if rotation gets wonky I just changed the COM to centroid from position
void DynamicObject::addForceAtPoint(glm::vec3 worldPoint, glm::vec3 worldForce) {
    glm::vec3 contactNormal = this->getBoundingVolume()->calculateContactNormal(worldPoint);
    float normalForceMagnitude =
        glm::dot(glm::normalize(worldForce), contactNormal) * glm::length(worldForce);
    glm::vec3 normalForce = normalForceMagnitude * contactNormal;
    glm::vec3 tangentialForce = worldForce - normalForce;
    tangentialForce = tangentialForce * 0.10f;  // for realism
    forceAcc += normalForce + tangentialForce;

    glm::vec3 point = worldPoint - position;  // change here
    glm::vec3 worldTorque = glm::cross(point, worldTorque);
    worldTorqueAcc += worldTorque;
    forceApplied = true;
}

const float VELOCITY_EPSILON = 2.5f;
const float ANGULAR_VELOCITY_EPSILON = 1.0f;
const float VELOCITY_CHANGE_EPSILON_SQUARED = 0.5f;

bool DynamicObject::shouldSleep(float duration) {
    bool velocityNearZero = glm::length(velocity) < VELOCITY_EPSILON &&
                            glm::length(angularVelocity) < ANGULAR_VELOCITY_EPSILON;
    bool isRestingContact = std::abs(glm::length2(velocity - (forceAcc * inverseMass * duration))) <
                            VELOCITY_CHANGE_EPSILON_SQUARED;
    // handles gravity mostly

    return velocityNearZero && isRestingContact;
}

const float SLEEP_THRESHOLD = 0.004 * 5.f;

void DynamicObject::update(float duration) {
    // The sleep timer logic might benefit from using a more sophisticated approach,
    // such as exponential decay, to handle intermittent small movements more gracefully.
    bool checkSleepCondition = shouldSleep(duration);
    if (checkSleepCondition && sleepTimer > SLEEP_THRESHOLD) {
        isAwake = false;
        sleepTimer += duration;
    }
    if (checkSleepCondition && sleepTimer < SLEEP_THRESHOLD && isAwake) {
        isAwake = true;
        sleepTimer += duration;
    }
    if (!checkSleepCondition && isAwake) {
        isAwake = true;
        sleepTimer = 0.0f;
    }
    if (isAwake) {
        integrate(duration);
        return;
    }
    if (!isAwake) {
        if (forceApplied) {
            isAwake = true;
            sleepTimer = 0.0f;
            integrate(duration);
        } else {
            velocity = glm::vec3(0.0f);
            angularVelocity = glm::vec3(0.0f);
            forceAcc = glm::vec3(0.0f);
            worldTorqueAcc = glm::vec3(0.0f);
        }
    }
}

void DynamicObject::integrate(float duration) {
    // Calculate total acceleration for this frame
    glm::vec3 totalAcceleration = acceleration + forceAcc * inverseMass;
    glm::vec3 totalAngularAcceleration =
        angularAccleration + inverseInertiaTensorLocal * worldToLocalVector(worldTorqueAcc);

    // Update velocities
    velocity += totalAcceleration * duration;
    angularVelocity += totalAngularAcceleration * duration;

    // Apply damping
    velocity *= pow(linearDamping, duration);
    angularVelocity *= pow(angularDamping, duration);

    // Update positions
    glm::vec3 deltaPosition = velocity * duration;
    glm::vec3 deltaAngularPosition = angularVelocity * duration;

    translate(deltaPosition);
    rotate(deltaAngularPosition);
    updateIitw();
    updateModelMatrix();

    // Clear forces (but keep base acceleration for things like gravity)
    forceAcc = glm::vec3(0.0f);
    worldTorqueAcc = glm::vec3(0.0f);
    localTorqueAcc = glm::vec3(0.0f);
}

glm::mat3 DynamicObject::getInverseInertiaTensorLocal(glm::mat3 inertiaTensor) {
    return glm::inverse(inertiaTensor);
}

glm::mat3 DynamicObject::getInverseInertiaTensorWorld(glm::mat3 inertiaTensor) {
    float det = glm::determinant(inertiaTensor);
    if (std::abs(det) < 1e-6) {
        std::cout << "Warning: inertiaTensor is close to singular!" << std::endl;
    }
    glm::mat3 iitw = glm::inverse(inertiaTensor);
    iitw = this->rotationMatrix * iitw * glm::transpose(this->rotationMatrix);
    return iitw;
}

void DynamicObject::setPropertiesCalcBV() {
    if (this->getCollisionType() != CollisionType::OBB &&
            this->getCollisionType() != CollisionType::ConvexHull ||
        this->getCollisionType() != CollisionType::Sphere) {
        std::cerr << "Error: Invalid narrowCollisionType" << std::endl;
    }
    switch (this->getCollisionType()) {
        case CollisionType::OBB:
            physicsPropertiesCalculator =
                new PhysicsPropertiesCalculator<OBB>(static_cast<OBB*>(getBoundingVolume()));
            break;
        case CollisionType::ConvexHull:
            physicsPropertiesCalculator = new PhysicsPropertiesCalculator<ConvexHull>(
                static_cast<ConvexHull*>(getBoundingVolume()));
            break;
        case CollisionType::Sphere:
            physicsPropertiesCalculator =
                new PhysicsPropertiesCalculator<Sphere>(static_cast<Sphere*>(getBoundingVolume()));
            break;
    }
}

PhysicsProperties DynamicObject::getBaseProperties() {
    if (physicsPropertiesCalculator == nullptr) {
        std::cerr << "Error: physicsPropertiesCalculator is null" << std::endl;
        throw std::runtime_error("physicsPropertiesCalculator is null");
    }

    auto result = physicsPropertiesCalculator->calculateBaseProperties(*this);
    return result;
}

void DynamicObject::printMemberVariables() const {
    std::cout << "UID: " << UID << std::endl;
    std::cout << "inverseMass: " << inverseMass << std::endl;
    std::cout << "inertiaTensorLocal: " << glm::to_string(inertiaTensorLocal) << std::endl;
    std::cout << "inverseInertiaTensorLocal: " << glm::to_string(inverseInertiaTensorLocal)
              << std::endl;
    std::cout << "inverseInertiaTensorWorld: " << glm::to_string(inverseInertiaTensorWorld)
              << std::endl;
    std::cout << "position: " << glm::to_string(position) << std::endl;
    std::cout << "angularPosition: " << glm::to_string(angularPosition) << std::endl;
    std::cout << "velocity: " << glm::to_string(velocity) << std::endl;
    std::cout << "angularVelocity: " << glm::to_string(angularVelocity) << std::endl;
    std::cout << "acceleration: " << glm::to_string(acceleration) << std::endl;
    std::cout << "angularAccleration: " << glm::to_string(angularAccleration) << std::endl;
    std::cout << "forceAcc: " << glm::to_string(forceAcc) << std::endl;
    std::cout << "torqueAcc: " << glm::to_string(localTorqueAcc) << std::endl;
    std::cout << "centroid: " << glm::to_string(centroid) << std::endl;
    std::cout << "principleAxes: " << glm::to_string(principleAxes) << std::endl;
    if (model != nullptr) {
        std::cout << "model: exists" << std::endl;
    } else {
        std::cout << "model: nullptr" << std::endl;
    }
    std::cout << "linearDamping: " << linearDamping << std::endl;
    std::cout << "angularDamping: " << angularDamping << std::endl;
    std::cout << "translationMatrix: " << glm::to_string(translationMatrix) << std::endl;
    std::cout << "rotationMatrix: " << glm::to_string(rotationMatrix) << std::endl;
    std::cout << "modelMatrix: " << glm::to_string(model->modelMatrix) << std::endl;
}
