#ifndef _PHYSICSPROPERTIESCALCULATOR
#define _PHYSICSPROPERTIESCALCULATOR

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
class DynamicObject;
class AABB;

class PhysicsPropertiesCalculatorBase {
public:
    virtual ~PhysicsPropertiesCalculatorBase() = default;
    virtual PhysicsProperties calculateBaseProperties(DynamicObject& obj) = 0;
    virtual glm::vec3 calculateIntersectionNormal(DynamicObject& obj, glm::vec3 worldPoint) = 0;

    // Add other pure virtual functions as needed
};

template<typename BoundingVolumeType>
class PhysicsPropertiesCalculator : public PhysicsPropertiesCalculatorBase {
private:
    BoundingVolumeType* bv;

public:
    PhysicsPropertiesCalculator(BoundingVolumeType* boundingVolume) : bv(boundingVolume) {}
    PhysicsProperties calculateBaseProperties(DynamicObject& obj) override;
    glm::vec3 calculateIntersectionNormal(DynamicObject& obj, glm::vec3 worldPoint) override;
};

template<>
class PhysicsPropertiesCalculator<AABB> : public PhysicsPropertiesCalculatorBase {
private:
    AABB* bv;
public:
    PhysicsPropertiesCalculator(AABB* boundingVolume) : bv(boundingVolume) {}

    PhysicsProperties calculateBaseProperties(DynamicObject& obj) override;
    glm::mat3 calculateInertiaTensorLocal(DynamicObject& obj);
    glm::mat3  calculatePrincipleAxes(DynamicObject& obj, glm::mat3 inertiaTensor);

    glm::vec3 calculateCentroid(DynamicObject& obj);
    glm::vec3 calculateIntersectionNormal(DynamicObject& obj, glm::vec3 worldPoint) override;
};

template<>
class PhysicsPropertiesCalculator<ConvexHull> : public PhysicsPropertiesCalculatorBase {
    private:
        ConvexHull* bv;
    public:AABB
        PhysicsPropertiesCalculator(ConvexHull* boundingVolume) : bv(boundingVolume) {}
        PhysicsProperties calculateBaseProperties(DynamicObject& obj) override;
        glm::vec3 calculateIntersectionNormal(DynamicObject& obj, glm::vec3 worldPoint) override;
}

#endif
