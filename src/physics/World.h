#ifndef _WORLD
#define _WORLD

#include <utility>
#include  <vector>
#include "Object.h"
#include "ObjectForceRegistry.h"
#include "GravityForceGenerator.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ObjectContact.h"
        



class World{ 

    public:
        // FORCE
        GravityForceGenerator Gravity;
        
        World() {}
        std::vector<Object> ObjectRegistry;
        ObjectForceRegistry ObjectForceRegistry;
        void checkCollisionCamera(Camera& camera);
        void checkCollisionObjects(float duration);
        void printObjectLibrary();
        void applyGravity();
        void drawWorldObjects(ShaderProgram* shader);
        void applyForceOnObject( Object &obj, ObjectForceGenerator &fg);
        void startFrame();
        void addObject(Object obj);
        void runPhysics(float duration);
        void integrateGlobal(float duration);

    protected:

};

#endif

