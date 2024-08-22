#ifndef _OBJECTFORCEGENERATOR
#define _OBJECTFORCEGENERATOR

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class DynamicObject;

class ObjectForceGenerator {
    public:
        ObjectForceGenerator() {}
        virtual void updateForce( DynamicObject* object, float duration) = 0;
};

#endif