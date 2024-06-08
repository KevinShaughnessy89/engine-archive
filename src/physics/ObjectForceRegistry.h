#ifndef _OBJECTFORCEREGISTRY
#define _OBJECTFORCEREGISTRY

#include "/home/kevinshaughnessy89/engine/src/physics/Object.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ObjectForceGenerator.h"
#include <vector>

class ObjectForceRegistry {

    protected:

        struct ObjectForceRegistration {
            Object* obj;
            ObjectForceGenerator* fg;
        };

    public:
        std::vector<ObjectForceRegistration> ForceRegistrations;
        void applyForceOnObject(Object &object, ObjectForceGenerator &fg);
        void updateForces(float duration);
        void remove(Object &object, ObjectForceGenerator* fg);
        void clear();
};

#endif