#ifndef _OBJECTCONTACT
#define _OBJECTCONTACT


#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/environment/GroundPlane.h"

class ObjectContact {

    public:

        ObjectContact(DynamicObject* obj1, DynamicObject* obj2) {
            ContactObject[0] = obj1;
            ContactObject[1] = obj2;

            contactNormal = -glm::normalize(obj1->velocity - obj2->velocity);
        }

        ObjectContact(DynamicObject* obj, GroundPlane* groundPlane) {
            ContactObject[0] = obj;
            ContactObject[1] = nullptr;
            contactNormal = groundPlane->getPlane().normal;
        }        
        
        PhysicsObject* ContactObject[2];
        float restitution = 0.50f;
        glm::vec3 contactNormal;
        void resolve(float duration);
        float calculateSeperatingVelocity() const;
        bool calculatePenetrationDepth(float& depth, int& axis);
    
    private:
        void resolveVelocity(float duration);
        void resolveInterpenetration(float duration);
        

};

#endif