#include "Object.h"
#include "ObjectForceGenerator.h"

class SpringForceGenerator : ObjectForceGenerator {

    protected:
        Object* other;
        float restLength;
        float springConstant;

    public:
        SpringForceGenerator( Object* other, float restLength, float springConstant) {this->other = other; this->restLength = restLength; this->springConstant = springConstant; }
        virtual void updateForce( Object* object, float duration);
};