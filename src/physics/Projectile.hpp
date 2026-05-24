#include "core/PrecompiledHeader.hpp"
#ifndef _PROJECTILE
#define _PROJECTILE

#include "collision/CollisionObject.hpp"
#include "collision/shapes/Ray.hpp"

#include "physics/DynamicObject.hpp"
#include "rendering/ModelUpdateable.hpp"

class Model;

class Projectile : public DynamicObject {
   public:
    std::string UID;
    static int bulletCount;
    int bulletID;
    Ray ray;
    float force;
    float maxLifetime;
    float currentLifetime;
    Projectile(std::string UID, std::string filepath, glm::vec3 position, glm::vec3 velocity,
               glm::vec3 acceleration, float inverseMass, float force,
               CollisionType boundingVolume);
    Projectile(const Projectile& other);
};

#endif
