#include "ProjectileForceGenerator.hpp"
#include "physics/DynamicObject.h"

void ProjectileForceGenerator::updateForce(DynamicObject* object, float duration) {
    object->addForceAtPoint(position, projectileForce);
}