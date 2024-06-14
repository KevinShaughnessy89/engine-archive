#ifndef _WORLD
#define _WORLD

#include <utility>
#include  <vector>
#include "ObjectForceRegistry.h"
#include "GravityForceGenerator.h"
        
class Object;
class ShaderProgram;
class Camera;
class ObjectContact;


class PhysicsManager{ 

    public:
        // FORCE
        GravityForceGenerator Gravity;
        
        PhysicsManager() {}

        std::vector<Object> ObjectRegistry;
        ObjectForceRegistry ObjectForceRegistry;
        void printObjectLibrary();
        void applyGravity();
        void drawObjects(ShaderProgram* shader);
        void applyForceOnObject( Object &obj, ObjectForceGenerator &fg);
        void addObject(Object obj);
        void runPhysics(float duration);
        void integrateGlobal(float duration);

    protected:

};

#endif

