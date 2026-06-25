#pragma once

#include "core/PrecompiledHeader.hpp"
#include "ContactPoint.hpp"

struct ResolvedConstraint {
    glm::vec3 position;
    glm::vec3 velocity;
    bool isGrounded;
};