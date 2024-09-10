#ifndef _STATICOBJECT
#define _STATICOBJECT

#include "core/PrecompiledHeader.h"
#include "physics/PhysicsObject.h"

class StaticObject : public PhysicsObject {
    public:
        StaticObject();
        StaticObject(std::string UID, std::string modelFilePath, glm::vec3 position, CollisionType narrowBoundingVolume);
        void integrate(float duration) override;
        void update(float duration) override;
};

#endif