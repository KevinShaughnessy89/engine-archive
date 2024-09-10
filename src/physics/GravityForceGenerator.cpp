#include "GravityForceGenerator.h"
#include "physics/DynamicObject.h"

void GravityForceGenerator::updateForce(DynamicObject* obj, float duration) {
    float inverseMass = obj->inverseMass;
    obj->addForce( gravity / inverseMass);
}