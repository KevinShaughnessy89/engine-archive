#pragma once

#include "physics/DynamicObject.hpp"

class Enemy : public DynamicObject {
   public:
    Enemy(std::string UID, glm::vec3 position, Model* model, CollisionType boundingVolume,
          int health, float inverseMass);

    int health;

    void runInference();
};
