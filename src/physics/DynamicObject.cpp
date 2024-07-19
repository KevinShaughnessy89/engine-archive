#include "DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/AABB.h"
#include "PhysicsPropertiesCalculator.h"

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
    this->linearDamping = 0.5f;
    this->angularDamping = 0.5f;
    this->assetType = Type::DynamicObject; 
}

DynamicObject::DynamicObject() : PhysicsObject() {
    initFieldsDefault();
}

DynamicObject::DynamicObject(std::string UID, std::string filePath, glm::vec3 position, Shape::Type boundingVolume) 
        : PhysicsObject(UID, position, filePath, boundingVolume) {
    initFieldsDefault();
    setPropertiesCalcBV();
    PhysicsProperties properties = getBaseProperties();
    this->inertiaTensorLocal = properties.inertiaTensor;
    this->inverseInertiaTensorLocal = getInverseInertiaTensorLocal(this->inertiaTensorLocal);
    this->inverseInertiaTensorWorld = getInverseInertiaTensorWorld(this->inertiaTensorLocal);
    this->principleAxes = properties.principleAxes;
    this->centroid = properties.centroid;
    std::cout << "initial centroid: " << glm::to_string(this->centroid) << std::endl;
}

void DynamicObject::updateIitw() {
    this->inverseInertiaTensorWorld = rotationMatrix * this->inverseInertiaTensorLocal * glm::transpose(rotationMatrix);
}

glm::vec3 DynamicObject::localToWorldPoint(glm::vec3 localPoint) {
    return glm::vec3(modelMatrix * glm::vec4(localPoint, 1.0f));
}

glm::vec3 DynamicObject::localToWorldVector(glm::vec3 localVector) {
    return rotationMatrix * localVector;
}

glm::vec3 DynamicObject::worldToLocalPoint(glm::vec3 worldPoint) {
    return glm::vec3(glm::inverse(modelMatrix) * glm::vec4(worldPoint, 1.0f));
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
        glm::vec3 contactNormal = this->boundingVolume->calculateIntersectionNormal(worldPoint);
        float normalForceMagnitude = glm::dot(glm::normalize(worldForce), contactNormal) * glm::length(worldForce);
        glm::vec3 normalForce = normalForceMagnitude * contactNormal;
        glm::vec3 tangentialForce = worldForce - normalForce;
        tangentialForce = tangentialForce * 0.30f; // for realism
        forceAcc += normalForce + tangentialForce;

        glm::vec3 point = worldPoint - position; // change here
        glm::vec3 worldTorque = glm::cross(point, worldTorque);
        worldTorqueAcc += worldTorque;
        forceApplied = true;
}

bool DynamicObject::shouldSleep(float duration) {
    bool forcesNearZero = glm::length(forceAcc) < Config::FORCE_EPSILON && glm::length(worldTorqueAcc) < Config::TORQUE_EPSILON;
    bool velocityNearZero = glm::length(velocity) < Config::VELOCITY_EPSILON && glm::length(angularVelocity) < Config::ANGULAR_VELOCITY_EPSILON;
    // handles gravity mostly
    glm::vec3 velocityChange = forceAcc * inverseMass * duration;
    glm::vec3 angularVelocityChange = worldTorqueAcc * inverseInertiaTensorWorld * duration;
    bool smallVelocityChange = glm::length(velocityChange) < Config::VELOCITY_CHANGE_EPSILON && glm::length(angularVelocityChange) 
            < Config::ANGULAR_VELOCITY_CHANGE_EPSILON;

    return forcesNearZero && velocityNearZero && smallVelocityChange;
}

int updateCounter = 0;
void DynamicObject::update(float duration) {
    // The sleep timer logic might benefit from using a more sophisticated approach, 
    // such as exponential decay, to handle intermittent small movements more gracefully.
    std::cout << UID << " isAwake: " << isAwake << std::endl;
    bool checkSleepCondition = shouldSleep(duration);
    
    if (checkSleepCondition && !forceApplied && sleepTimer > Config::SLEEP_THRESHOLD) {
        isAwake = false;
        sleepTimer += duration;
        return;
    } else if (checkSleepCondition && !forceApplied && sleepTimer > 0 && sleepTimer < Config::SLEEP_THRESHOLD) {
        isAwake = true;
        sleepTimer += duration;
        if (updateCounter++ == 2) {
            // consider adding a gradual increase in damping
            integrate(duration);
            updateCounter = 0;
        }
    } else if (!checkSleepCondition || forceApplied) {
        isAwake = true;
        sleepTimer = 0.0f;
        integrate(duration);
    }
    
}

void DynamicObject::integrate(float duration) {
        glm::vec3 lastFrameAcceleration = acceleration;
        lastFrameAcceleration += forceAcc * inverseMass;

        glm::vec3 lastFrameAngularAcceleration = this->angularAccleration;
        lastFrameAngularAcceleration += inverseInertiaTensorLocal * worldToLocalVector(worldTorqueAcc);

        velocity += lastFrameAcceleration * duration;
        angularVelocity += lastFrameAngularAcceleration * duration;

        velocity *= pow(linearDamping, duration);
        angularVelocity *= pow(angularDamping, duration);
        
        glm::vec3 deltaPosition = velocity * duration;
        glm::vec3 deltaAngularPosition = angularVelocity * duration;

        translate(deltaPosition);
        rotate(deltaAngularPosition);
        updateIitw();
        updateModelMatrix();
        printMemberVariables();
        this->boundingVolume->update(*this);
        forceAcc = glm::vec3(0.0f);
        worldTorqueAcc = glm::vec3(0.0f);
        localTorqueAcc = glm::vec3(0.0f);
        forceApplied = false;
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
    switch (this->volumeType) {
        case Shape::Type::AABB:
            physicsPropertiesCalculator = new PhysicsPropertiesCalculator<AABB>(static_cast<AABB*>(boundingVolume));
            break;

    }
}

PhysicsProperties DynamicObject::getBaseProperties() {
    return physicsPropertiesCalculator->calculateBaseProperties(*this);
}

void DynamicObject::printMemberVariables() const {
        std::cout << "UID: " << UID << std::endl;
        std::cout << "inverseMass: " << inverseMass << std::endl;
        std::cout << "inertiaTensorLocal: " << glm::to_string(inertiaTensorLocal) << std::endl;
        std::cout << "inverseInertiaTensorLocal: " << glm::to_string(inverseInertiaTensorLocal) << std::endl;
        std::cout << "inverseInertiaTensorWorld: " << glm::to_string(inverseInertiaTensorWorld) << std::endl;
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
        if (objectModel != nullptr) {
            std::cout << "objectModel: exists" << std::endl;
        } else {
            std::cout << "objectModel: nullptr" << std::endl;
        }
        std::cout << "linearDamping: " << linearDamping << std::endl;
        std::cout << "angularDamping: " << angularDamping << std::endl;
        std::cout << "translationMatrix: " << glm::to_string(translationMatrix) << std::endl;
        std::cout << "rotationMatrix: " << glm::to_string(rotationMatrix) << std::endl;
        std::cout << "modelMatrix: " << glm::to_string(modelMatrix) << std::endl;
}