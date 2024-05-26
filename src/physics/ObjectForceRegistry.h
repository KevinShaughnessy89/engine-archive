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
        
        typedef std::vector<ObjectForceRegistration> Registry;
        inline static Registry registrations;

        void add(Object* object, ObjectForceGenerator* fg);
        void remove(Object* object, ObjectForceGenerator* fg);
        void clear();
        static void updateForces(float duration);
};

#endif