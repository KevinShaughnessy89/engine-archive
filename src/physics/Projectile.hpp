#ifndef _PROJECTILE
#define _PROJECTILE

#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/Ray.hpp"
#include "physics/PhysicsObject.hpp"

class Model;

class Projectile : public PhysicsObject {

    public:
        static int bulletCount;
        int bulletID;
        Model* objectModel;
        Ray m_ray;
        float force;
        float maxLifetime;
        float currentLifetime;
        Projectile(std::string UID, Model* model, glm::vec3 position, int staticFlag,
                   float inverseMass, float force);
        Projectile(const Projectile& other);
        void setMotion(glm::vec3 origin, glm::vec3 direction);
        void integrate(float duration) override;
        glm::vec3 getPosition();
        void update(float duration) override;
};

#endif