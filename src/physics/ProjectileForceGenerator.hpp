#include "core/PrecompiledHeader.hpp"
#ifndef _PROJECTILEFORCEGENERATOR
#define _PROJECTILEFORCEGENERATOR

#include "ObjectForceGenerator.hpp"
class DynamicObject;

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
        void updateForce(DynamicObject* object, float duration);        
};
#endif
