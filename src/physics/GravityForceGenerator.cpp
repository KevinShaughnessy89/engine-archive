#include "core/PrecompiledHeader.hpp"
#include "GravityForceGenerator.hpp"
#include "physics/DynamicObject.hpp"

void GravityForceGenerator::updateForce(DynamicObject* obj, float duration) {
    float inverseMass = obj->inverseMass;
    obj->addForce( gravity / inverseMass);
}
