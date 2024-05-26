#include "SpringForceGenerator.h"

void SpringForceGenerator::updateForce( Object* object ) {
    glm::vec3 force  = object->getPosition();
    force -= other->getPosition();

    float magnitude = 0.0;
    magnitude = abs(magnitude - restLength);
    magnitude *= springConstant;

    force.normalize();
    force *= magnitude;
    object->addForce(force)
}