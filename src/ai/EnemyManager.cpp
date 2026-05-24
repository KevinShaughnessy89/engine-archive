#include "core/PrecompiledHeader.hpp"
#include "EnemyManager.hpp"

#include "Enemy.hpp"

void EnemyManager::addEnemy(std::shared_ptr<Enemy> newEnemy) {
    enemies.push_back(newEnemy);
}
