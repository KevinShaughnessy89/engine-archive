#include "ObjectForceGenerator.h"

class GravityForceGenerator : ObjectForceGenerator {

    virtual void updateForce(Object* obj, float duration) {
        float mass = obj->getMass();
        obj->addForce(mass * 3) // f = ma
    }
};