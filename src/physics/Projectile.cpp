#include "Projectile.hpp"

Projectile::Projectile(std::string UID, std::string modelFilePath, float inverseMass, float initialAcceleration) 
                        : Object(UID, modelFilePath) {
    this->inverseMass = inverseMass;
    this->initialAcceleration = initialAcceleration;
}

void Projectile::setMotion(glm::vec3 origin, glm::vec3 direction) {
    // create ray
    m_ray.origin = origin;
    m_ray.direction = glm::normalize(direction);
    m_ray.position = origin;
    // projectile attributes
    this->position = origin;
    this->velocity = glm::vec3(0.0f, 0.0f, 0.0f);
    // this has to get upgraded. Consider using something with Joules
    this->forceAcc += this->initialAcceleration * glm::normalize(direction) / inverseMass;
}

void Projectile::integrate(float duration) {
    Object::integrate(duration);
}

void updateRay() {
    // update ray position
}

glm::vec3 Projectile::getPosition() {
    return this->position;
}