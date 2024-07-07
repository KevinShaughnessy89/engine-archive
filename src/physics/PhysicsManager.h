#ifndef _WORLD
#define _WORLD

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
        
class Object;
class ShaderProgram;
class Camera;
class ObjectContact;
#include "ObjectForceRegistry.h"
#include "GravityForceGenerator.h"
#include "ProjectileForceGenerator.hpp"

class PhysicsManager{ 

    public:
        // FORCE
        GravityForceGenerator Gravity;

        PhysicsManager() {}
        std::vector<Object> ObjectRegistry;
        ObjectForceRegistry ObjectForceRegistry;
        void printObjectLibrary();
        void applyGravity();
        void applyProjectileForce(glm::vec3 position, glm::vec3 direction, float force, Object* object);
        void drawObjects(ShaderProgram* shader);
        void verifyMaterialUniform(ShaderProgram* shader);
        void applyForceOnObject( Object &obj, ObjectForceGenerator &fg);
        void addObject(Object obj);
        void runPhysics(float duration);
        void integrateGlobal(float duration);

    protected:

};

#endif

