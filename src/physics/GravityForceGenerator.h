#ifndef _GRAVITYFORCEGENERATOR
#define _GRAVITYFORCEGENERATOR

#include "ObjectForceGenerator.h"

class GravityForceGenerator : public ObjectForceGenerator {

    public:
        GravityForceGenerator() {}

        glm::vec3 gravity = glm::vec3(0.0f, -9.81f, 0.0f);

        virtual void updateForce(DynamicObject* obj, float duration) {
            float inverseMass = obj->inverseMass;
            obj->addForce( gravity / inverseMass);
        }
    };

#endif