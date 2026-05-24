#pragma once
#include "core/PrecompiledHeader.hpp"

class Enemy;

class EnemyManager {
   public:
    std::vector<std::shared_ptr<Enemy>> enemies;

    void addEnemy(std::shared_ptr<Enemy> newEnemy);
};
