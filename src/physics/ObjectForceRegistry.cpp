#include "ObjectForceRegistry.h"
#include "/home/kevinshaughnessy89/engine/src/physics/Object.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ObjectForceGenerator.h"

// it's important that the object library in World isn't modified to cause these to be in error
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
        // Increment the iterator *before* checking the end condition again
        it = ForceRegistrations.begin();  // Start from the beginning each time
  }
}