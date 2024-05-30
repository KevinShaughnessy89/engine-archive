#ifndef _OBJECTFORCEREGISTRY
#define _OBJECTFORCEREGISTRY

#include "IOpenGL.h"
#include "Object.h"
#include "ObjectForceGenerator.h"
#include <vector>

class ObjectForceRegistry {

    protected:

        struct ObjectForceRegistration {
            Object* obj;
            ObjectForceGenerator* fg;
        };

    public:
        std::vector<ObjectForceRegistration> ForceRegistrations;
        void applyForceOnObject(Object* object, ObjectForceGenerator* fg);
        void updateForces();
        void remove(Object* object, ObjectForceGenerator* fg);
        void clear();
};

static ObjectForceRegistry _ObjectForceRegistry;

#endif