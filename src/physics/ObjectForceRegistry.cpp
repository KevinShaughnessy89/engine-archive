#include "core/PrecompiledHeader.hpp"
#include "ObjectForceRegistry.hpp"
#include "physics/DynamicObject.hpp"
#include "physics/ObjectForceGenerator.hpp"
#include "physics/PhysicsObject.hpp"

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
