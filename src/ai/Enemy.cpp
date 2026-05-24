#include "core/PrecompiledHeader.hpp"
#include "Enemy.hpp"

#include "ai/rust/ai_infer/src/ai_infer.hpp"

Enemy::Enemy(std::string UID, glm::vec3 position, Model* model, CollisionType boundingVolume,
             int health, float inverseMass)
    : DynamicObject(UID, model, position, boundingVolume), health(health) {
    this->inverseMass = inverseMass;
}

void Enemy::runInference() {
    float features[3]{this->position.x, this->position.y, this->position.z};
    float out[2];
    int result = infer(features, 3, out, 2);
}