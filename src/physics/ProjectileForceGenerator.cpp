#include "ProjectileForceGenerator.hpp"
#include "physics/DynamicObject.hpp"

void ProjectileForceGenerator::updateForce(DynamicObject* object, float duration) {
    object->addForceAtPoint(position, projectileForce);
}