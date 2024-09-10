#include "Projectile.hpp"
#include "collision/shapes/Ray.h"
#include "rendering/Model.h"
#include "collision/shapes/CollisionShape.h"

int Projectile::bulletCount = 0;

// these constructor can be rethought more deliberately
Projectile::Projectile(std::string UID, std::string modelFilePath, glm::vec3 position, int staticFlag, float inverseMass, 
                        float force) 
                        : PhysicsObject(UID, position, modelFilePath, CollisionType::OBB) {
    this->force = force;
    this->position = position;
    maxLifetime = 2.0f;
    currentLifetime = 0.0f;
}

Projectile::Projectile(const Projectile& other) : PhysicsObject(other) {
    this->m_ray = other.m_ray;
    this->bulletID = bulletCount++; // only increment bullet count for copies
    this->force = other.force;
    this->maxLifetime = other.maxLifetime;
    this->currentLifetime = other.currentLifetime;
}

void Projectile::setMotion(glm::vec3 origin, glm::vec3 direction) {
    // create ray
    m_ray.origin = origin;
    m_ray.direction = glm::normalize(direction);
    this->position = origin;
}

void Projectile::update(float duration) {
    return;
}

void Projectile::integrate(float duration) {
    return;
}

glm::vec3 Projectile::getPosition() {
    return this->position;
}