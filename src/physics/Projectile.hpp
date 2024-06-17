#ifndef _PROJECTILE
#define _PROJECTILE

#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/physics/Object.h"

class Projectile : public Object {

    public:
        static int bulletCount;
        int bulletID;
        Ray m_ray;
        float initialAcceleration;
        Projectile(std::string UID, std::string modelFilePath, float inverseMass, float initialAcceleration);
        Projectile(const Projectile& other);
        void setMotion(glm::vec3 origin, glm::vec3 direction);
        void integrate(float duration);
        glm::vec3 getPosition();

        bool operator==(const Projectile& other) const {
            return this->bulletID == other.bulletID;
        }
        
};

#endif