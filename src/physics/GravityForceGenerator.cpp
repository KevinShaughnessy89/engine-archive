#include "GravityForceGenerator.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"

void GravityForceGenerator::updateForce(DynamicObject* obj, float duration) {
    float inverseMass = obj->inverseMass;
    obj->addForce( gravity / inverseMass);
}