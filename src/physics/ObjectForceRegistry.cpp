#include "ObjectForceRegistry.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ObjectForceGenerator.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"

void ObjectForceRegistry::applyForceOnObject( DynamicObject* obj, ObjectForceGenerator* fg ) {
    ObjectForceRegistration temp {obj,fg};
    ForceRegistrations.push_back(temp);
}

void ObjectForceRegistry::updateForces(float duration) {
  auto it = ForceRegistrations.begin();
  while (it != ForceRegistrations.end()) {
        it->fg->updateForce(it->obj, duration);
        // delete pointer to objectforcegenerator?
        ForceRegistrations.erase(it);
        it = ForceRegistrations.begin();  // Start from the beginning each time
  }
}