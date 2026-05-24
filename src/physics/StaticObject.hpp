#include "core/PrecompiledHeader.hpp"
#ifndef _STATICOBJECT
#define _STATICOBJECT


#include "physics/PhysicsObject.hpp"

class StaticObject : public PhysicsObject {
   public:
    StaticObject();
    StaticObject(std::string UID, Model* model, glm::vec3 position,
                 CollisionType narrowBoundingVolume);
    void integrate(float duration) override;
    void update(float duration) override;
};

#endif
