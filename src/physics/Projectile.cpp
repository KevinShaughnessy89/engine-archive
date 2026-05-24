#include "core/PrecompiledHeader.hpp"
#include "Projectile.hpp"

#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/Ray.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Model.hpp"

int Projectile::bulletCount = 0;

Projectile::Projectile(std::string UID, std::string filepath, glm::vec3 position,
                       glm::vec3 velocity, glm::vec3 acceleration, float inverseMass, float force,
                       CollisionType boundingVolume)
    : DynamicObject(UID, new Model(filepath), position, boundingVolume),
      force(force),
      maxLifetime(1000.0f),
      currentLifetime(0.0f) {
    this->UID = UID;
    this->position = position;
    this->inverseMass = inverseMass;
    this->velocity = velocity;
    this->acceleration = acceleration;
    this->bulletID = bulletCount++;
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
