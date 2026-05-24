#include "core/PrecompiledHeader.hpp"
#ifndef _WORLD
#define _WORLD

#include "GravityForceGenerator.hpp"
#include "ObjectForceRegistry.hpp"


class ProjectileForceGenerator;
class ObjectForceRegistry;
class PhysicsObject;
class ShaderProgram;
class Camera;
class StaticObject;
class CollisionShape;
class DynamicObject;

class PhysicsManager {
   public:
    // FORCE
    GravityForceGenerator Gravity;

    PhysicsManager() {}
    std::vector<std::shared_ptr<StaticObject>> staticObjectRegistry;
    std::vector<std::shared_ptr<DynamicObject>> dynamicObjectRegistry;
    ObjectForceRegistry objectForceRegistry;
    void printObjectLibrary();
    void applyGravity();
    void applyProjectileForce(glm::vec3 position, glm::vec3 direction, float force,
                              std::shared_ptr<DynamicObject> object);
    void applyForceOnObject(std::shared_ptr<DynamicObject> dynamicObject, ObjectForceGenerator* fg);
    void addDynamicObject(std::shared_ptr<DynamicObject> obj);
    void addStaticObject(std::shared_ptr<StaticObject> obj);
    void runPhysics(float duration);
    void integrateGlobal(float duration);

   protected:
};

#endif
