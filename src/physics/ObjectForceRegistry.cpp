#include "ObjectForceRegistry.h"


void ObjectForceRegistry::add( Object* obj, ObjectForceGenerator* fg ) {
    ObjectForceRegistration tempRegistration {obj,fg};
    registrations.push_back( tempRegistration );
}

void ObjectForceRegistry::updateForces(float duration) {

    Registry::iterator i = registrations.begin();

    for (; i !=registrations.end(); i++) {
        i->fg->updateForce( i->obj, duration);
    }

}