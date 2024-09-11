#pragma once

#include "collision/shapes/geometry/GeometryObject.hpp"

class Model;
class PhysicsObject;

class SphereGeometry : public GeometryObject {

    public:
        glm::vec3 initialCenter;
        glm::vec3 currentCenter;
        float radius;
        SphereGeometry() = default;
        void setRadius(float radius);
        void defineBoundingVolume(Model* objectModel) override;
        void update(PhysicsObject* obj) override;
};