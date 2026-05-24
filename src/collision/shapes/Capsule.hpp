#pragma once
#include "core/PrecompiledHeader.hpp"



class Capsule {

    glm::vec3 start;   // bottom center point of capsule (feet)
    glm::vec3 end;     // top center point of capsule (head)
    float radius;
    glm::vec3 sweepDir = glm::vec3(0, -1, 0);
    float sweepLength = 5;
}
