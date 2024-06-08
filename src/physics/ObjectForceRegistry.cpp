#include "ObjectForceRegistry.h"

void ObjectForceRegistry::applyForceOnObject( Object* obj, ObjectForceGenerator* fg ) {
    ObjectForceRegistration temp {obj,fg};
    ForceRegistrations.push_back(temp);
}

void ObjectForceRegistry::updateForces(float duration) {
    std::cout << "got into updateForces duration: " << duration << std::endl;
    for (auto i = ForceRegistrations.begin(); i != ForceRegistrations.end(); i++) {
        (*i).obj->speak();
        i->fg->updateForce(i->obj, duration);
    }
}