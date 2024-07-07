#include "Projectile.hpp"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"

int Projectile::bulletCount = 0;

// these constructor can be rethought more deliberately
Projectile::Projectile(std::string UID, std::string modelFilePath, glm::vec3 position, int staticFlag, float inverseMass, 
                        float force) 
                        : Object(UID, modelFilePath) {
    this->staticFlag = staticFlag;
    this->inverseMass = inverseMass;
    this->force = force;
    this->position = position;
}

Projectile::Projectile(const Projectile& other) : Object(other) {
    this->m_ray = other.m_ray;
    this->bulletID = bulletCount++; // only increment bullet count for copies
    this->force = other.force;
}

void Projectile::setMotion(glm::vec3 origin, glm::vec3 direction) {
    // create ray
    m_ray.origin = origin;
    m_ray.direction = direction;
    this->position = origin;
}

void Projectile::integrate(float duration) {
    Object::integrate(duration);
}

glm::vec3 Projectile::getPosition() {
    return this->position;
}