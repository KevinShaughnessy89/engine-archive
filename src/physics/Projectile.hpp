#ifndef _PROJECTILE
#define _PROJECTILE

#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/Ray.hpp"

class Model;

class Projectile {

    public:
        std::string UID;
        glm::vec3 position;
        glm::vec3 inverseMass;
        static int bulletCount;
        int bulletID;
        Ray m_ray;
        float force;
        float maxLifetime;
        float currentLifetime;
        Projectile(std::string UID, glm::vec3 position, int staticFlag,
                   float inverseMass, float force);
        Projectile(const Projectile& other);
        void setMotion(glm::vec3 origin, glm::vec3 direction);
        void integrate(float duration);
        glm::vec3 getPosition();
        void update(float duration);
};

#endif