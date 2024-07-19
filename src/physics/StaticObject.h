#ifndef _STATICOBJECT
#define _STATICOBJECT

#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

class StaticObject : public PhysicsObject {
    public:
        StaticObject();
        StaticObject(std::string UID, std::string modelFilePath, glm::vec3 position, Shape::Type boundingVolume);
        void integrate(float duration) override;
        void update(float duration) override;
};

#endif