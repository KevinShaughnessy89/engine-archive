#ifndef _PHYSICSPROPERTIESCALCULATOR
#define _PHYSICSPROPERTIESCALCULATOR

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
class DynamicObject;
class OBB;
class ConvexHull;

class PhysicsPropertiesCalculatorBase {
public:
    virtual ~PhysicsPropertiesCalculatorBase() = default;
    virtual PhysicsProperties calculateBaseProperties(DynamicObject& obj) = 0;

    // Add other pure virtual functions as needed
};

template<typename BoundingVolumeType>
class PhysicsPropertiesCalculator : public PhysicsPropertiesCalculatorBase {
private:
    BoundingVolumeType* bv;

public:
    PhysicsPropertiesCalculator(BoundingVolumeType* narrowBoundingVolume) : bv(narrowBoundingVolume) {}
    PhysicsProperties calculateBaseProperties(DynamicObject& obj) override;
};

template<>
class PhysicsPropertiesCalculator<OBB> : public PhysicsPropertiesCalculatorBase {
private:
    OBB* bv;
public:
    PhysicsPropertiesCalculator(OBB* narrowBoundingVolume) : bv(narrowBoundingVolume) {}

    PhysicsProperties calculateBaseProperties(DynamicObject& obj) override;
    glm::mat3 calculateInertiaTensorLocal(DynamicObject& obj);
    glm::mat3  calculatePrincipleAxes(DynamicObject& obj, glm::mat3 inertiaTensor);

    glm::vec3 calculateCentroid(DynamicObject& obj);
};

template<>
class PhysicsPropertiesCalculator<ConvexHull> : public PhysicsPropertiesCalculatorBase {
    private:
        ConvexHull* bv;
    public:
        PhysicsPropertiesCalculator(ConvexHull* narrowBoundingVolume) : bv(narrowBoundingVolume) {}
        PhysicsProperties calculateBaseProperties(DynamicObject& obj) override;
        glm::mat3 calculateInertiaTensorLocal(DynamicObject& obj);
        glm::mat3 calculatePrincipleAxes(DynamicObject& obj, glm::mat3 inertiaTensor);
        glm::vec3 calculateCentroid(DynamicObject& obj);

};

#endif
