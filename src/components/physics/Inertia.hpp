#pragma once

#include "core/PrecompiledHeader.hpp"

struct Inertia {
    glm::mat3 inertiaTensorLocal;
    glm::mat3 inverseInertiaTensorLocal;
    glm::mat3 inverseInertiaTensorWorld;
    glm::mat4 rotationMatrix;
};