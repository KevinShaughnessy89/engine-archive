#pragma once

#include "collision/shapes/geometry/GeometryObject.hpp"

class Model;
class PhysicsObject;
class Plane;

class PlaneGeometry : GeometryObject{

    public:
        PlaneGeometry() {}
        static bool isPointOnPlane(Plane* plane, const glm::vec3& point);
};
