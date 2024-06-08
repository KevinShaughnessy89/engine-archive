#ifndef _GRAVITYFORCEGENERATOR
#define _GRAVITYFORCEGENERATOR

#include "ObjectForceGenerator.h"

class GravityForceGenerator : public ObjectForceGenerator {

    public:
        GravityForceGenerator() {}

        glm::vec3 gravity = glm::vec3(0.0f, -0.000002f, 0.0f);

        virtual void updateForce(Object* obj, float duration) {
            float mass = obj->getMass();
            obj->addForce(mass * gravity);
        }
    };

#endif