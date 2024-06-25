#include "Projectile.hpp"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"

int Projectile::bulletCount = 0;

// these constructor can be rethought more deliberately
Projectile::Projectile(std::string UID, std::string modelFilePath, glm::vec3 position, int staticFlag, float inverseMass, 
                        float initialAcceleration) 
                        : Object(UID, modelFilePath) {
    this->staticFlag = staticFlag;
    this->inverseMass = inverseMass;
    this->initialAcceleration = initialAcceleration;
    this->position = position;
}

Projectile::Projectile(const Projectile& other) : Object(other) {
    this->m_ray = other.m_ray;
    this->bulletID = bulletCount++; // only increment bullet count for copies
    this->initialAcceleration = other.initialAcceleration;
}

void Projectile::setMotion(glm::vec3 origin, glm::vec3 direction) {
    // create ray
    m_ray.origin = origin;
    m_ray.direction = direction;
    this->position = origin;
    // this has to get upgraded. Consider using something with Joules
    this->forceAcc += this->initialAcceleration * glm::normalize(direction) / inverseMass;
}

void Projectile::integrate(float duration) {
    Object::integrate(duration);
}

glm::vec3 Projectile::getPosition() {
    return this->position;
}