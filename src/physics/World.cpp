#include "World.h"
#include <experimental/filesystem>

void World::startFrame() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        i->clearForceAccumulators();
        i->calculateDerivedData();
    }
}

void World::applyGravity() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        if (i->staticFlag == 0) {
            ObjectForceRegistry.applyForceOnObject(*i, Gravity);
        }
    }
}


void World::printObjectLibrary() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        std::cout << "World object library, object: " << i->UID << std::endl;
    }
}

// adds pointer without transfering ownership
void World::addObject(Object object) {
    ObjectRegistry.push_back(object);
}

void World::integrateGlobal(float duration) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        i->speak();
        i->integrate(duration);
    }   
}

void World::drawWorldObjects(ShaderProgram* shader) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        i->Draw(*shader);
    }
}

// Make bounding shapes child classes from BoundingVolume. Then have a polymorphic checkCollision()
void World::checkCollision(Camera& camera) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        if (TestAABBAABB(camera.getCameraAABB(), i->getObjectAABB()) == 1) {
            //
        }
    }
}

void World::applyForceOnObject( Object &obj, ObjectForceGenerator &fg ) {
    ObjectForceRegistry.applyForceOnObject(obj,fg);
}

void World::runPhysics(float duration) {
    ObjectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}