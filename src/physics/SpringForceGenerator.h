#include "Object.h"
#include "ObjectForceGenerator.h"

class SpringForceGenerator : ObjectForceGenerator {

    protected:
        Object* other;
        float restLength;
        float springConstant;

    public:
        SpringForceGenerator( Object* other, float restLength, float springConstant) : other(other),
                             restLength(restLength), springConstant(springConstant) {}
        
        virtual void updateForce( Object* object, float duration) {
            glm::vec3 force  = object->getPosition();
            force -= other->getPosition();

            float magnitude = 0.0;
            magnitude = abs(magnitude - restLength);
            magnitude *= springConstant;

            force.normalize();
            force *= magnitude;
            object->addForce(force)
        }
};