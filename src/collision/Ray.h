#ifndef _RAY
#define _RAY

#include "BoundingBox.h"

struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;
    glm::vec3 position;
    glm::vec3 velocity;
};

// Considering adding functionaliy where the direction of the camera is considered when determining first axis to check
// could probably be better
bool isIntersecting(Ray ray, AABB box);

#endif
