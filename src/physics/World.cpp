#include "World.h"
#include "ObjectForceRegistry.h"
#include <experimental/filesystem>

void World::startFrame() {
    Objects::iterator i = objectRegistry->begin();

    for (; i != objectRegistry->end(); i++) {
        i->clearForceAccumulators();
        i->calculateDerivedData();
    }
}

void World::addObject( string path ) {
    Object* obj = new Object(path);
    objectRegistry->push_back(*obj);
}

void World::applyForceOnObject( Object* obj, ObjectForceGenerator* fg ) {
    objectForceRegister->add( obj,fg );
}

void World::integrateGlobal(float duration) {
    Objects::iterator i = objectRegistry->begin();

    for (; i != objectRegistry->end(); i++) {
        i->integrate(duration);
    }   
}

void World::runPhysics(float duration) {
    ObjectForceRegistry::updateForces(duration);
    integrateGlobal(duration);
}