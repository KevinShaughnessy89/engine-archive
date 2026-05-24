#pragma once
#include "core/PrecompiledHeader.hpp"

class Plane;

class PlaneContactDetails {
public:
    PlaneContactDetails() {}
    // FeatureID getFeatureID(const glm::vec3& point);
    static glm::vec3 getPlanePlaneIntersectionPoint(const Plane* first, const Plane* second);
    static float getPenetrationDepth(const Plane* plane, const glm::vec3& point);
};
