#ifndef _WORLD
#define _WORLD

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "ObjectForceRegistry.h"
#include "GravityForceGenerator.h"

class ProjectileForceGenerator;
class ObjectForceRegistry;
class PhysicsObject;
class ShaderProgram;
class Camera;
class StaticObject;
class CollisionShape;
class DynamicObject;

class PhysicsManager{ 

    public:
        // FORCE
        GravityForceGenerator Gravity;

        PhysicsManager() {}
        std::vector<StaticObject*> StaticObjectRegistry;
        std::vector<DynamicObject*> DynamicObjectRegistry;
        ObjectForceRegistry ObjectForceRegistry;
        void printObjectLibrary();
        void applyGravity();
        void applyProjectileForce(glm::vec3 position, glm::vec3 direction, float force, DynamicObject* object);
        void drawObjects(ShaderProgram* shader);
        glm::mat3 calculateInverseTranspose(glm::mat4 modelMatrix);
        void applyForceOnObject( DynamicObject* dynamicObject, ObjectForceGenerator* fg);
        void addDynamicObject(DynamicObject* obj);
        void addStaticObject(StaticObject* obj);
        void runPhysics(float duration);
        void integrateGlobal(float duration);

    protected:

};

#endif

