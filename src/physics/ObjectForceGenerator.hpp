#pragma once

#include "core/PrecompiledHeader.hpp"

class ObjectForceGenerator {
    public:
        ObjectForceGenerator() {}
        virtual void updateForce( DynamicObject* object, float duration) = 0;
};

#endif
