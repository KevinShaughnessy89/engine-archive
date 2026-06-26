#include "core/PrecompiledHeader.hpp"
#include "PhysicsManager.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "GravityForceGenerator.hpp"
#include "ProjectileForceGenerator.hpp"
#include "core/Core.hpp"
#include "components/physics/PhysicsComponents.hpp"

void PhysicsManager::init() {}

void PhysicsManager::applyGravity(float duration)
{
    auto view = Registry.view<InverseMass, Position, Velocity, Acceleration>();

    for (auto e : view)
    {
        gravityForceGenerator.updateForce(Registry, e, duration);
    }
}

void PhysicsManager::applyProjectileForce(glm::vec3 position,
                                          glm::vec3 direction,
                                          float forceMagnitude,
                                          entt::entity e)
{
    ProjectileForceGenerator pf(position, direction, forceMagnitude);

    pf.updateForce(Registry, e, 0.0f);
}

void PhysicsManager::integrateGlobal(float duration)
{
    auto view = Registry.view<
        Acceleration,
        Velocity,
        Force,
        InverseMass,
        Torque,
        Inertia,
        Sleep
    >();

    for (auto e : view)
    {
        update(e, duration);
    }
}

void PhysicsManager::applyForceOnObject(entt::entity e,
                                        const glm::vec3& force)
{
    auto& f = Registry.get<Force>(e);
    f.accumulated += force;
}

void PhysicsManager::runPhysics(float duration)
{
    applyGravity();
    objectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}

// ResolvedConstraint PhysicsManager::resolveKinematicMove(
//     glm::vec3& newPosition,
//     glm::vec3& newVelocity,
//     CollisionShape boundingVolume)
// {
//     std::vector<ContactManifoldPtr> results =
//         Collision.checkIntersectionsAtPoint(newPosition, boundingVolume);

//     return kinematicResolver.resolveCollisionConstraint(
//         newPosition, newVelocity, results);
// }

static constexpr float VELOCITY_EPSILON                = 2.5f;
static constexpr float ANGULAR_VELOCITY_EPSILON        = 1.0f;
static constexpr float VELOCITY_CHANGE_EPSILON_SQUARED = 0.5f;
static constexpr float SLEEP_THRESHOLD                 = 0.004f * 5.0f;

void PhysicsManager::updateIitw(Orientation& rot, Inertia& i)
{
    i.inverseInertiaTensorWorld =
        rot.rotationMatrix *
        i.inverseInertiaTensorLocal *
        glm::transpose(rot.rotationMatrix);
}

glm::vec3 PhysicsManager::localToWorldPoint(const Position& pos,
                                             const Orientation& rot,
                                             glm::vec3 localPoint)
{
    return pos.value + rot.rotationMatrix * localPoint;
}

glm::vec3 PhysicsManager::localToWorldVector(const Orientation& rot,
                                              glm::vec3 localVector)
{
    return rot.rotationMatrix * localVector;
}

glm::vec3 PhysicsManager::worldToLocalPoint(const Position& pos,
                                             const Orientation& rot,
                                             glm::vec3 worldPoint)
{
    return glm::transpose(rot.rotationMatrix) * (worldPoint - pos.value);
}

glm::vec3 PhysicsManager::worldToLocalVector(const Orientation& rot,
                                              glm::vec3 worldVector)
{
    return glm::transpose(rot.rotationMatrix) * worldVector;
}

glm::vec3 PhysicsManager::getVelocityAtPoint(const Velocity& vel,
                                            const glm::vec3& angularVelocity,
                                            const Position& pos,
                                            const glm::vec3& point)
{
    return vel.linear +
           glm::cross(vel.angular, point - pos.value);
}

void PhysicsManager::addForce(entt::entity e, const glm::vec3& force)
{
    auto& f = Registry.get<Force>(e);
    auto& s = Registry.get<Sleep>(e);
    f.accumulated += force;
    s.forceApplied = true;
}

void PhysicsManager::addForceAtPoint(entt::entity e,
                                     glm::vec3 worldPoint,
                                     glm::vec3 worldForce)
{
    auto& pos = Registry.get<Position>(e);
    auto& force = Registry.get<Force>(e);
    auto& torque = Registry.get<Torque>(e);
=
    glm::vec3 contactNormal =
        volume.shape->calculateContactNormal(worldPoint);

    float normalForceMagnitude =
        glm::dot(glm::normalize(worldForce), contactNormal) *
        glm::length(worldForce);

    glm::vec3 normalForce     = normalForceMagnitude * contactNormal;
    glm::vec3 tangentialForce = (worldForce - normalForce) * 0.10f;

    force.accumulated += normalForce + tangentialForce;

    glm::vec3 momentArm = worldPoint - pos.value;
    glm::vec3 worldTorque = glm::cross(momentArm, worldForce);

    torque.worldTorqueAcc += worldTorque;

    force.forceApplied = true;
}

bool PhysicsManager::shouldSleep(entt::entity e, float duration)
{
    auto& vel = Registry.get<Velocity>(e);
    auto& force = Registry.get<Force>(e);
    auto& invMass = Registry.get<InverseMass>(e);

    bool velocityNearZero =
        glm::length(vel.linear) < VELOCITY_EPSILON &&
        glm::length(vel.angular) < ANGULAR_VELOCITY_EPSILON;

    bool isRestingContact =
        glm::length2(vel.linear - (force.accumulated * invMass.value * duration))
        < VELOCITY_CHANGE_EPSILON_SQUARED;

    return velocityNearZero && isRestingContact;
}

void PhysicsManager::update(entt::entity e, float duration)
{
    bool shouldSleepNow = shouldSleep(e, duration);

    auto& sleep   = Registry.get<Sleep>(e);
    auto& vel     = Registry.get<Velocity>(e);
    auto& force   = Registry.get<Force>(e);
    auto& torque  = Registry.get<Torque>(e);

    if (shouldSleepNow)
        sleep.sleepTimer += duration;
    else
        sleep.sleepTimer = 0.0f;

    if (sleep.sleepTimer > SLEEP_THRESHOLD)
        sleep.isAwake = false;

    if (sleep.isAwake)
    {
        integrate(e, duration);
        return;
    }

    if (force.forceApplied)
    {
        sleep.isAwake = true;
        sleep.sleepTimer = 0.0f;
        integrate(e, duration);
        return;
    }

    vel.linear  = glm::vec3(0.0f);
    vel.angular = glm::vec3(0.0f);

    force.accumulated = glm::vec3(0.0f);
    torque.worldTorqueAcc = glm::vec3(0.0f);
}