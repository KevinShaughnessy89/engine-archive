#ifndef _PROJECTILE
#define _PROJECTILE

#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class Model;

class Projectile : public PhysicsObject {

    public:
        static int bulletCount;
        int bulletID;
        Ray m_ray;
        float force;
        float maxLifetime;
        float currentLifetime;
        Projectile(std::string UID, std::string modelFilePath, glm::vec3 position, int staticFlag,
                   float inverseMass, float force);
        Projectile(const Projectile& other);
        void setMotion(glm::vec3 origin, glm::vec3 direction);
        void integrate(float duration) override;
        glm::vec3 getPosition();
        void update(float duration) override;
};

#endif