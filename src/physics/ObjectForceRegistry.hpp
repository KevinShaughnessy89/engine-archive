#include "core/PrecompiledHeader.hpp"
#ifndef _OBJECTFORCEREGISTRY
#define _OBJECTFORCEREGISTRY



class DynamicObject;
class ObjectForceGenerator;

class ObjectForceRegistry {

    protected:

        struct ObjectForceRegistration {
            DynamicObject* obj;
            ObjectForceGenerator* fg;
        };

    public:
        std::vector<ObjectForceRegistration> ForceRegistrations;
        void applyForceOnObject(DynamicObject* object, ObjectForceGenerator* fg);
        void updateForces(float duration);
        void remove(DynamicObject* object, ObjectForceGenerator* fg);
        void clear();
};

#endif
