#include "Enemy.hpp"

Enemy::Enemy(std::string UID, glm::vec3 position, Model* model, CollisionType boundingVolume,
             int health, float inverseMass)
    : DynamicObject(UID, model, position, boundingVolume), health(health) {
    this->inverseMass = inverseMass;
}
