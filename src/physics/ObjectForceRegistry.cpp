#include "ObjectForceRegistry.h"
#include "/home/kevinshaughnessy89/engine/src/physics/Object.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ObjectForceGenerator.h"

void ObjectForceRegistry::applyForceOnObject( Object &obj, ObjectForceGenerator &fg ) {
    ObjectForceRegistration temp {&obj,&fg};
    ForceRegistrations.push_back(temp);
}

void ObjectForceRegistry::updateForces(float duration) {
  // Use a separate iterator for removal
  auto it = ForceRegistrations.begin();
  while (it != ForceRegistrations.end()) {
        it->fg->updateForce(it->obj, duration);
        // Erase the element after processing it (it won't point to the removed element)
        ForceRegistrations.erase(it);
        // reset the iterator *before* checking the end condition again
        it = ForceRegistrations.begin();  // Start from the beginning each time
  }
}