#include "Projectile.hpp"
#include "collision/shapes/Ray.hpp"
#include "rendering/Model.hpp"
#include "collision/shapes/CollisionShape.hpp"

int Projectile::bulletCount = 0;

// these constructor can be rethought more deliberately
Projectile::Projectile(std::string UID, Model* model, glm::vec3 position, int staticFlag, float inverseMass, 
                        float force) 
                        : PhysicsObject(UID, position, model, CollisionType::OBB) {
    this->force = force;
    this->position = position;
    this->objectModel = model;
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