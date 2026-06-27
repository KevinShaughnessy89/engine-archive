#include "Enemy.hpp"

#include "ai/rust/ai_infer/src/ai_infer.hpp"
#include "core/PrecompiledHeader.hpp"

Enemy::Enemy() {
}

// void Enemy::runInference() {
// // float features[3]{this->position.x, this->position.y, this->position.z};
// float out[2];
// int result = infer(features, 3, out, 2);
// }