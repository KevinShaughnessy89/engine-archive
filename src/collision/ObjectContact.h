#ifndef _OBJECTCONTACT
#define _OBJECTCONTACT


#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/physics/Object.h"

class ObjectContact {

    public:

        ObjectContact(Object* obj1, Object* obj2) {
            ContactObject[0] = obj1;
            ContactObject[1] = obj2;

            contactNormal = -glm::normalize(obj1->getVelocity() - obj2->getVelocity());
        }
        
        Object* ContactObject[2];

        float restitution = 0;
        glm::vec3 contactNormal;
        void resolve(float duration);
        float calculateSeperatingVelocity() const;
        bool calculatePenetrationDepth(float& depth, int& axis);
    
    private:
        void resolveVelocity(float duration);
        void resolveInterpenetration(float duration);
        

};

#endif