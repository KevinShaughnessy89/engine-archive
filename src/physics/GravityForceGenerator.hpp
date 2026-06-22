#include "core/PrecompiledHeader.hpp"
#ifndef _GRAVITYFORCEGENERATOR
#define _GRAVITYFORCEGENERATOR

#include "ObjectForceGenerator.hpp"
class DynamicObject;

class GravityForceGenerator : public ObjectForceGenerator {
   public:
    GravityForceGenerator() {}
    glm::vec3 gravity = glm::vec3(0.0f, -40.0f, 0.0f);
    void updateForce(DynamicObject* obj, float duration) override;
};

#endif
