#ifndef _PROJECTILEFORCEGENERATOR
#define _PROJECTILEFORCEGENERATOR

#include "ObjectForceGenerator.h"

class ProjectileForceGenerator : public ObjectForceGenerator {

    public:
        ProjectileForceGenerator(glm::vec3 position, glm::vec3 projectileForce = glm::vec3(10.0f, 10.0f, 10.0f));
        glm::vec3 position;
        glm::vec3 projectileForce;
        void updateForce( Object* object, float duration);
};

#endif

void ProjectileForceGenerator::updateForce(Object* object, float duration) {
    object->addForceAtPoint(position, projectileForce);
}