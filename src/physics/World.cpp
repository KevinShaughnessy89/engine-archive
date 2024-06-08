#include "World.h"
#include <experimental/filesystem>

void World::startFrame() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        (*i)->clearForceAccumulators();
        (*i)->calculateDerivedData();
    }
}

void World::applyGravity() {
    std::cout << "in applyGravity before for loop\n";
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        std::cout << "got into applyGravity with object: \n";
        Object* myObject = *i;
        myObject->speak();
        ObjectForceRegistry.applyForceOnObject(myObject, Gravity);
    }
}

void World::printObjectLibrary() {
    std::cout << "in printObjectLibrary()\n";
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        std::cout << "World object library, object: " << (*i)->UID << std::endl;
    }
}

void World::addObject( Object* obj ) {
    ObjectRegistry.push_back(obj);
}

void World::integrateGlobal(float duration) {
    std::cout << "got into integrateGlobal() duration: " << duration << std::endl;
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        (*i)->speak();
        (*i)->integrate(duration);
    }   
}

void World::applyForceOnObject( Object* obj, ObjectForceGenerator* fg ) {
    ObjectForceRegistry.applyForceOnObject(obj,fg);
}

void World::runPhysics(float duration) {
    std::cout << "got in runPhysics() duration: " << duration << std::endl;
    ObjectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}