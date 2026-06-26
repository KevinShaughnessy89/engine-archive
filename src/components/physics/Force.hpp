#pragma once

#include "core/PrecompiledHeader.hpp"

struct Force {
    glm::vec3 accumulated;
    glm::vec3 worldTorqueAccumulated;
    float magnitude;
};