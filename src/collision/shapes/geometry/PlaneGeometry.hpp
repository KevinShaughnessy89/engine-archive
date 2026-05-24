#pragma once
#include "core/PrecompiledHeader.hpp"

#include "collision/shapes/geometry/GeometryObject.hpp"

class Model;
class PhysicsObject;
class Plane;

class PlaneGeometry : GeometryObject {
   public:
    PlaneGeometry() {}
    static bool isPointOnPlane(Plane* plane, const glm::vec3& point);
    static glm::vec3 projectPointOntoPlane(const glm::vec3& point, const glm::vec3& planeNormal,
                                           float planeOffset);
};
