#include "ObjectForceRegistry.h"

void ObjectForceRegistry::applyForceOnObject( Object* obj, ObjectForceGenerator* fg ) {
    ObjectForceRegistration temp {obj,fg};
    ForceRegistrations.push_back(temp);
}

void ObjectForceRegistry::updateForces(float duration) {
    for (auto i = ForceRegistrations.begin(); i != ForceRegistrations.end(); i++) {
        i->fg->updateForce(i->obj, duration);
    }
}