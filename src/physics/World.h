#ifndef _WORLD
#define _WORLD

#include  <vector>
#include "Object.h"
#include "ObjectForceRegistry.h"
#include "GravityForceGenerator.h"
        

class World{ 

    public:
        // FORCE
        glm::vec3 gravity = glm::vec3(0.0f,-1.0f,0.0f);
        GravityForceGenerator* Gravity = new GravityForceGenerator(gravity);

        World() {}
        std::vector<Object*> ObjectRegistry;
        ObjectForceRegistry ObjectForceRegistry;
        void printObjectLibrary();
        void applyGravity();
        void applyForceOnObject( Object* obj, ObjectForceGenerator* fg_);
        void startFrame();
        void addObject(Object* obj);
        void runPhysics(float duration);
        void integrateGlobal(float duration);

    protected:

};

static World _WorldManager;

#endif

