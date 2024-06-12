#include "World.h"
#include <experimental/filesystem>

void World::startFrame() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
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
        i->integrate(duration);
    }   
}

void World::drawWorldObjects(ShaderProgram* shader) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        i->Draw(*shader);
    }
}

// Make bounding shapes child classes from BoundingVolume. Then have a polymorphic checkCollision()
void World::checkCollisionCamera(Camera& camera) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        if (isColliding(camera.getCameraAABB(), i->getObjectAABB())) {
            //
        }
    }
}

void World::checkCollisionObjects(float duration) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        for (auto j = ObjectRegistry.begin(); j != ObjectRegistry.end() && i != j; j++) {
            if (isColliding(i->getObjectAABB(), j->getObjectAABB()) == 1) {
                //std::cout << "collision detected: " << i->UID << " hit " << j->UID << std::endl;
                ObjectContact contact(&(*i),&(*j));
                contact.resolve(duration);
            }
        }
    }
}


void World::applyForceOnObject( Object &obj, ObjectForceGenerator &fg ) {
    ObjectForceRegistry.applyForceOnObject(obj,fg);
}

void World::runPhysics(float duration) {

    // need to check if collision or not, if yes then resolve() if no then integrate().
    // resolve() should update the modelMatrix accordingly but both can't run in the 
    // same frame. Right now resolve() isn't having any affect on the model matrix.
    applyGravity();
    ObjectForceRegistry.updateForces(duration);
    checkCollisionObjects(duration);
    integrateGlobal(duration);
}

