#include "PhysicsManager.h"
#include <experimental/filesystem>
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ObjectContact.h"
#include "Object.h"

void PhysicsManager::applyGravity() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        if (i->staticFlag == 0) {
            ObjectForceRegistry.applyForceOnObject(*i, Gravity);
        }
    }
}

void PhysicsManager::printObjectLibrary() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        std::cout << "PhysicsManager object library, object: " << i->UID << std::endl;
    }
}

// adds pointer without transfering ownership
void PhysicsManager::addObject(Object object) {
    ObjectRegistry.push_back(object);
}

void PhysicsManager::integrateGlobal(float duration) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        i->integrate(duration);
    }   
}

void PhysicsManager::drawObjects(ShaderProgram* shader) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        i->Draw(*shader);
    }
}


void PhysicsManager::applyForceOnObject( Object &obj, ObjectForceGenerator &fg ) {
    ObjectForceRegistry.applyForceOnObject(obj,fg);
}

void PhysicsManager::runPhysics(float duration) {

    // need to check if collision or not, if yes then resolve() if no then integrate().
    // resolve() should update the modelMatrix accordingly but both can't run in the 
    // same frame. Right now resolve() isn't having any affect on the model matrix.
    applyGravity();
    ObjectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}

