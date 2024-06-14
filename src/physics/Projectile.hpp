#ifndef _PROJECTILE
#define _PROJECTILE

#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/physics/Object.h"

class Projectile : public Object {

    public:
        Ray m_ray;
        float initialAcceleration;
        Projectile(std::string UID, std::string modelFilePath, float inverseMass, float initialAcceleration);
        void setMotion(glm::vec3 origin, glm::vec3 direction);
        void integrate(float duration);
        glm::vec3 getPosition();

        
};

#endif