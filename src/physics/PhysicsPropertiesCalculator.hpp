#include "core/PrecompiledHeader.hpp"
#ifndef _PHYSICSPROPERTIESCALCULATOR
#define _PHYSICSPROPERTIESCALCULATOR



class DynamicObject;
class OBB;
class ConvexHull;
class Sphere;

struct PhysicsProperties {
    glm::mat3 inertiaTensor;
    glm::mat3 principleAxes;
    glm::vec3 centroid;
};

class PhysicsPropertiesCalculatorBase {
   public:
    virtual ~PhysicsPropertiesCalculatorBase() = default;
    virtual PhysicsProperties calculateBaseProperties(DynamicObject& obj) = 0;

    // Add other pure virtual functions as needed
};

// Primary template declaration
template <typename BoundingCollisionType>
class PhysicsPropertiesCalculator : public PhysicsPropertiesCalculatorBase {
   private:
    BoundingCollisionType* bv;

   public:
    PhysicsPropertiesCalculator(BoundingCollisionType* boundingVolume) : bv(boundingVolume) {}
    PhysicsProperties calculateBaseProperties(DynamicObject& obj) override;
};

// Template specializations
template <>
class PhysicsPropertiesCalculator<Sphere> : public PhysicsPropertiesCalculatorBase {
   private:
    Sphere* bv;

   public:
    PhysicsPropertiesCalculator(Sphere* boundingVolume) : bv(boundingVolume) {}
    PhysicsProperties calculateBaseProperties(DynamicObject& obj) override;
    glm::mat3 calculateInertiaTensorLocal(DynamicObject& obj);
    glm::mat3 calculatePrincipleAxes(DynamicObject& obj, glm::mat3 inertiaTensor);
    glm::vec3 calculateCentroid(DynamicObject& obj);
};

template <>
class PhysicsPropertiesCalculator<OBB> : public PhysicsPropertiesCalculatorBase {
   private:
    OBBData& bv;

   public:
    PhysicsPropertiesCalculator(OBBData& boundingVolume) : bv(boundingVolume) {}

    PhysicsProperties calculateBaseProperties(DynamicObject& obj) override;
    glm::mat3 calculateInertiaTensorLocal(DynamicObject& obj);
    glm::mat3 calculatePrincipleAxes(DynamicObject& obj, glm::mat3 inertiaTensor);

    glm::vec3 calculateCentroid(DynamicObject& obj);
};

template <>
class PhysicsPropertiesCalculator<ConvexHull> : public PhysicsPropertiesCalculatorBase {
   private:
    ConvexHull* bv;

   public:
    PhysicsPropertiesCalculator(ConvexHull* boundingVolume) : bv(boundingVolume) {}
    PhysicsProperties calculateBaseProperties(DynamicObject& obj) override;
    glm::mat3 calculateInertiaTensorLocal(DynamicObject& obj);
    glm::mat3 calculatePrincipleAxes(DynamicObject& obj, glm::mat3 inertiaTensor);
    glm::vec3 calculateCentroid(DynamicObject& obj);
};

#endif
