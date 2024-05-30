#include "World.h"
#include "ObjectForceRegistry.h"
#include <experimental/filesystem>

void World::startFrame() {
    for (auto i = objectRegistry->begin(); i != objectRegistry->end(); i++) {
        i->clearForceAccumulators();
        i->calculateDerivedData();
    }
}

void World::addObject( Object* obj ) {
    objectRegistry.push_back(obj);
}

void World::integrateGlobal(float duration) {
    for (auto i = objectRegistry.begin(); i != objectRegistry.end(); i++) {
        (*i)->integrate(duration);
    }   
}

void World::runPhysics(float duration) {
    _ObjectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}