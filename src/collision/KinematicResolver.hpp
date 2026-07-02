#pragma once

#include "ResolvedConstraint.hpp"
#include "components/rendering/CameraState.hpp"
#include "entt-main/src/entt/entt.hpp"

struct KinematicResolverConfig {
    float thresholdDownSlope = 0.7f;
    float thresholdUpSlope = 1.3f;
};

class KinematicResolver {
   public:
    static ResolvedConstraint resolveCollisionConstraint(
        glm::vec3 position, const std::vector<entt::entity>& candidates, const CameraState& state);
    static bool checkIsGrounded(const glm::vec3& normal);
};