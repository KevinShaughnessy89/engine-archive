#ifndef _OBJECTFORCEGENERATOR
#define _OBJECTFORCEGENERATOR

#include "core/PrecompiledHeader.h"

class DynamicObject;

class ObjectForceGenerator {
    public:
        ObjectForceGenerator() {}
        virtual void updateForce( DynamicObject* object, float duration) = 0;
};

#endif