#include "Projectile.hpp"

#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/Ray.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Model.hpp"

int Projectile::bulletCount = 0;

// these constructor can be rethought more deliberately
Projectile::Projectile(std::string UID, std::string filepath, glm::vec3 position, float velocity,
                       float acceleration, int staticFlag, float inverseMass, float force)
    : force(force),
      position(position),
      UID(UID),
      inverseMass(inverseMass),
      velocity(velocity),
      acceleration(acceleration) {
    maxLifetime = 1000.0f;
    currentLifetime = 0.0f;
    model = new Model(filepath);
}

void Projectile::createModel() {
}

std::vector<UniformData>& Projectile::updateModelUniforms() {
    latestUniforms.clear();
    latestUniforms.push_back(UniformData("model", model->modelMatrix));
    latestUniforms.push_back(UniformData("inverseTranspose", model->inverseTranspose));
    return latestUniforms;
}

Projectile::Projectile(const Projectile& other) {
    this->ray = other.ray;
    this->position = other.position;
    this->UID = other.UID;
    this->inverseMass = other.inverseMass;
    this->velocity = other.velocity;
    this->acceleration = other.acceleration;
    this->model = new Model(*other.model);
    this->bulletID = bulletCount++;  // only increment bullet count for copies
    this->force = other.force;
    this->maxLifetime = other.maxLifetime;
    this->currentLifetime = other.currentLifetime;
}

void Projectile::setMotion(glm::vec3 origin, glm::vec3 direction) {
    // create ray
    ray.origin = origin;
    ray.direction = glm::normalize(direction);
    this->position = origin;
}

void Projectile::update(float duration) {
    return;
}

void Projectile::integrate(float duration) {
    this->velocity += acceleration * duration;
    this->position += velocity * ray.direction * duration;
    model->modelMatrix = glm::translate(glm::mat4(1.0f), this->position);
    model->inverseTranspose = model->calculateInverseTranspose();
    updateCollisionObject(this->model);
}

glm::vec3 Projectile::getPosition() {
    return this->position;
}

void Projectile::initCollisionObject(GeometricData geoData) {
    CollisionObject::initCollisionObject(calculateGeometricData());
}

GeometricData Projectuile::calculateGeometricData() {
    return model->calculateGeometricData();
}
