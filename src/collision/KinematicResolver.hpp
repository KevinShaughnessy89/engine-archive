#pragma once

#include "ResolvedConstraint.hpp"
#include "collision/ContactManifold.hpp"

struct KinematicResolverConfig {
    float thresholdDownSlope = 0.7f;
    float thresholdUpSlope = 1.3f;
};

class KinematicResolver {
   public:
    ResolvedConstraint resolveCollisionConstraint(glm::vec3 position, glm::vec3 velocity,
                                                  const std::vector<ContactManifold>& manifold);
    bool checkIsGrounded(const glm::vec3& normal);
};