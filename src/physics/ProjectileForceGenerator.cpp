#include "ProjectileForceGenerator.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"

void ProjectileForceGenerator::updateForce(DynamicObject* object, float duration) {
    object->addForceAtPoint(position, projectileForce);
}