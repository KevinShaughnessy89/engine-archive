#ifndef _OBJECTFORCEGENERATOR
#define _OBJECTFORCEGENERATOR

#include "IOpenGL.h"
#include "Object.h"

class ObjectForceGenerator {
    public:
        virtual void updateForce( Object* object, float duration) = 0;
};

#endif