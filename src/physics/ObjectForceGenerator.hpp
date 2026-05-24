#include "core/PrecompiledHeader.hpp"
#ifndef _OBJECTFORCEGENERATOR
#define _OBJECTFORCEGENERATOR



class DynamicObject;

class ObjectForceGenerator {
    public:
        ObjectForceGenerator() {}
        virtual void updateForce( DynamicObject* object, float duration) = 0;
};

#endif
