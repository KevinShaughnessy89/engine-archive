#include "core/PrecompiledHeader.hpp"
#include "PhysicsManager.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "DynamicObject.hpp"
#include "GravityForceGenerator.hpp"
#include "PhysicsObject.hpp"
#include "ProjectileForceGenerator.hpp"
#include "StaticObject.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "core/Core.hpp"
#include "core/Core.hpp"
#include "core/EventType.hpp"

void PhysicsManager::init() {

}

void PhysicsManager::applyGravity() {
    for (auto& object : dynamicObjectRegistry) {
        objectForceRegistry.applyForceOnObject(object.get(), &Gravity);
    }

    for (auto& projectile : Projectiles.activeProjectiles) {
        objectForceRegistry.applyForceOnObject(projectile.get(), &Gravity);
    }
    }
}

void PhysicsManager::applyProjectileForce(glm::vec3 position, glm::vec3 direction, float force,
                                          std::unique_ptr<DynamicObject> object) {
    ProjectileForceGenerator* pf = new ProjectileForceGenerator(position, direction, force);
    objectForceRegistry.applyForceOnObject(object.get(), pf);
}

void PhysicsManager::printObjectLibrary() {
    for (auto i = dynamicObjectRegistry.begin(); i != dynamicObjectRegistry.end(); i++) {
        std::cout << "PhysicsManager object library, object: " << (*i)->UID << std::endl;
    }
}

void PhysicsManager::addDynamicObject(std::unique_ptr<DynamicObject> object) {
    dynamicObjectRegistry.push_back(object);
}

void PhysicsManager::addStaticObject(std::unique_ptr<StaticObject> object) {
    staticObjectRegistry.push_back(object);
}

void PhysicsManager::integrateGlobal(float duration) {
    for (auto& object : dynamicObjectRegistry) {
        object->update(duration);
    }

    Projectiles.update(duration);
}

void PhysicsManager::applyForceOnObject(std::unique_ptr<DynamicObject> object,
                                        ObjectForceGenerator* fg) {
    objectForceRegistry.applyForceOnObject(object.get(), fg);
}

void PhysicsManager::runPhysics(float duration) {
    applyGravity();
    objectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}

void PhysicsManager::addStaticGeometry(StaticGeometrySourcePtr obj, int minX, int maxX, int minZ, int maxZ, int gridSize) {
    staticGeometryRegistry.addStaticGeometry(obj, minX, maxX, minZ, maxZ, gridSize);
}

SweepReturnPair PhysicsManager::sweep() {

    std::vector<CollisionObjectPtr> dynamicObjects = dynamicObjectRegistry;

    std::vector<CollisionGeometryCandidatePair> staticGeometryPairs;

    for (auto dynamicObject : dynamicObjectRegistry) {
        staticGeometryPairs.push_back({
            dynamicObject,
            staticGeometryRegistry.getStaticGeometry(dynamicObject.position);
        })
    }

    return std::make_pair<staticGeometryPairs, dynamicObjects>;
}

ResolvedConstraint PhysicsManager::resolveKinematicMove(glm::vec3& newPosition, glm::vec3& newVelocity, CollisionShape boundingVolume) {
    
    std::vector<ContactManifoldPtr> results = Collision.checkIntersectionsAtPoint(newPosition, boundingVolume);

    return kinematicResolver.resolveCollisionConstraint(newPosition, newVelocity, results);

}

void PhysicsManager::onChunkCreated(const Event& event) {
    if (event.type == EventType::CHUNK_GENERATED_EVENT) {
        auto terrainSource = std::get<StaticGeometrySourcePtr>(event.data);
        Physics.addStaticGeometry(terrainSource, terrainSource->minX, terrainSource->maxX, terrainSource->minZ, terrainSource->maxZ, terrainSource->gridSize);
    }
}

// ── Constants ───────────────────────────────────────────────────────
static constexpr float VELOCITY_EPSILON                = 2.5f;
static constexpr float ANGULAR_VELOCITY_EPSILON        = 1.0f;
static constexpr float VELOCITY_CHANGE_EPSILON_SQUARED = 0.5f;
static constexpr float SLEEP_THRESHOLD                 = 0.004f * 5.0f;

// ── Inertia tensor ──────────────────────────────────────────────────
void PhysicsManager::updateIitw(DynamicObject& obj) {
    obj.inverseInertiaTensorWorld =
        obj.rotationMatrix
        * obj.inverseInertiaTensorLocal
        * glm::transpose(obj.rotationMatrix);
}

// ── Coordinate-space helpers ─────────────────────────────────────────
glm::vec3 PhysicsManager::localToWorldPoint(DynamicObject& obj, glm::vec3 localPoint) {
    return glm::vec3(obj.model->modelMatrix * glm::vec4(localPoint, 1.0f));
}

glm::vec3 PhysicsManager::localToWorldVector(DynamicObject& obj, glm::vec3 localVector) {
    return obj.rotationMatrix * localVector;
}

glm::vec3 PhysicsManager::worldToLocalPoint(DynamicObject& obj, glm::vec3 worldPoint) {
    return glm::vec3(glm::inverse(obj.model->modelMatrix) * glm::vec4(worldPoint, 1.0f));
}

glm::vec3 PhysicsManager::worldToLocalVector(DynamicObject& obj, glm::vec3 worldVector) {
    return glm::transpose(obj.rotationMatrix) * worldVector;
}

glm::vec3 PhysicsManager::getVelocityAtPoint(const DynamicObject& obj, const glm::vec3& point) {
    return obj.velocity + glm::cross(obj.angularVelocity, point - obj.position);
}

// ── Force application ────────────────────────────────────────────────
void PhysicsManager::addForce(DynamicObject& obj, const glm::vec3& force) {
    obj.forceAcc += force;
    obj.forceApplied = true;
}

void PhysicsManager::addForceAtPoint(DynamicObject& obj,
                                     glm::vec3 worldPoint,
                                     glm::vec3 worldForce) {
    glm::vec3 contactNormal =
        obj.getBoundingVolume()->calculateContactNormal(worldPoint);

    float normalForceMagnitude =
        glm::dot(glm::normalize(worldForce), contactNormal) * glm::length(worldForce);
    glm::vec3 normalForce     = normalForceMagnitude * contactNormal;
    glm::vec3 tangentialForce = (worldForce - normalForce) * 0.10f;

    obj.forceAcc += normalForce + tangentialForce;

    // NOTE: original code had a self-referential bug here:
    //   glm::cross(point, worldTorque)  <-- worldTorque was uninitialized
    // Fixed to cross the moment arm with the applied force instead.
    glm::vec3 momentArm  = worldPoint - obj.position;
    glm::vec3 worldTorque = glm::cross(momentArm, worldForce);
    obj.worldTorqueAcc += worldTorque;

    obj.forceApplied = true;
}

// ── Sleep ────────────────────────────────────────────────────────────
bool PhysicsManager::shouldSleep(const DynamicObject& obj, float duration) {
    bool velocityNearZero =
        glm::length(obj.velocity)        < VELOCITY_EPSILON &&
        glm::length(obj.angularVelocity) < ANGULAR_VELOCITY_EPSILON;

    bool isRestingContact =
        std::abs(glm::length2(obj.velocity - (obj.forceAcc * obj.inverseMass * duration)))
        < VELOCITY_CHANGE_EPSILON_SQUARED;

    return velocityNearZero && isRestingContact;
}

// ── Update ───────────────────────────────────────────────────────────
void PhysicsManager::update(DynamicObject& obj, float duration) {
    bool checkSleepCondition = shouldSleep(obj, duration);

    if (checkSleepCondition && obj.sleepTimer > SLEEP_THRESHOLD) {
        obj.isAwake = false;
        obj.sleepTimer += duration;
    } else if (checkSleepCondition && obj.sleepTimer <= SLEEP_THRESHOLD && obj.isAwake) {
        obj.sleepTimer += duration;   // still awake, accumulating toward threshold
    } else if (!checkSleepCondition && obj.isAwake) {
        obj.sleepTimer = 0.0f;        // activity detected; reset timer
    }

    if (obj.isAwake) {
        integrate(obj, duration);
        return;
    }

    // Object is asleep
    if (obj.forceApplied) {
        obj.isAwake    = true;
        obj.sleepTimer = 0.0f;
        integrate(obj, duration);
    } else {
        obj.velocity        = glm::vec3(0.0f);
        obj.angularVelocity = glm::vec3(0.0f);
        obj.forceAcc        = glm::vec3(0.0f);
        obj.worldTorqueAcc  = glm::vec3(0.0f);
    }
}

// ── Integrate ────────────────────────────────────────────────────────
void PhysicsManager::integrate(DynamicObject& obj, float duration) {
    glm::vec3 totalAcceleration =
        obj.acceleration + obj.forceAcc * obj.inverseMass;

    glm::vec3 totalAngularAcceleration =
        obj.angularAccleration
        + obj.inverseInertiaTensorLocal * worldToLocalVector(obj, obj.worldTorqueAcc);

    obj.velocity        += totalAcceleration        * duration;
    obj.angularVelocity += totalAngularAcceleration * duration;

    obj.velocity        *= glm::pow(obj.linearDamping,  duration);
    obj.angularVelocity *= glm::pow(obj.angularDamping, duration);

    obj.translate(velocity        * duration);  // keep on obj: mutates transform state
    obj.rotate   (angularVelocity * duration);
    updateIitw(obj);
    obj.updateModelMatrix();
    obj.updateCollisionObject(obj.model);

    obj.forceAcc       = glm::vec3(0.0f);
    obj.worldTorqueAcc = glm::vec3(0.0f);
    obj.localTorqueAcc = glm::vec3(0.0f);
}