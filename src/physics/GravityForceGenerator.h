#ifndef _GRAVITYFORCEGENERATOR
#define _GRAVITYFORCEGENERATOR

#include "ObjectForceGenerator.h"

class GravityForceGenerator : public ObjectForceGenerator {

    public:
        GravityForceGenerator(glm::vec3 gravity) : gravity(gravity) {}

        glm::vec3 gravity;

        virtual void updateForce(Object* obj, float duration) {
            float mass = obj->getMass();
            obj->addForce(mass * gravity);
        }
    };

#endif