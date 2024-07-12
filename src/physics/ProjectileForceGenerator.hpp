#ifndef _PROJECTILEFORCEGENERATOR
#define _PROJECTILEFORCEGENERATOR

#include "ObjectForceGenerator.h"

class ProjectileForceGenerator : public ObjectForceGenerator {

    public:
        ProjectileForceGenerator(glm::vec3 position, glm::vec3 direction, float force) :
        position(position),
        direction(direction),
        force(force) {
            projectileForce = glm::normalize(direction) * force;
        }
        glm::vec3 position;
        glm::vec3 direction;
        float force;
        glm::vec3 projectileForce;
        void updateForce(DynamicObject* object, float duration) {
            object->addForceAtPoint(position, projectileForce);
        }
};

#endif