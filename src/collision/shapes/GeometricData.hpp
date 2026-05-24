#pragma once
#include "core/PrecompiledHeader.hpp"

#include "collision/QuickHull/QuickHull.hpp"

struct GeometricData {
    glm::vec3 min;
    glm::vec3 max;
    std::vector<quickhull::Vector3<float>> pointCloud;
};
