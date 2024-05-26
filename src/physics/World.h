#ifndef _WORLD
#define _WORLD

#include  <vector>
#include "Object.h"
#include "ObjectForceRegistry.h"

class World{ 

    public:
        World();
        typedef std::vector<Object> Objects;
        Objects* objectRegistry;
        ObjectForceRegistry* objectForceRegister;
        void applyForceOnObject( Object* obj, ObjectForceGenerator* fg_);
        void startFrame();
        void addObject(string path);
        void runPhysics(float duration);
        void integrateGlobal(float duration);

    protected:

};

#endif