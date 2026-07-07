#include "KinematicResolver.hpp"

#include "collision/shapes/Ray.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"
#include "environment/TriangleManager.hpp"

ResolvedConstraint KinematicResolver::resolveCollisionConstraint(
    glm::vec3 position, const std::vector<uint32_t>& candidates, const CameraState& state,
    double deltaTime) {
    bool isGrounded = false;

    if (candidates.size() == 0) {
        return {position, false};
    }

    // headHeight alone is a fixed-distance snap tolerance, so it only holds up at a steady frame
    // rate. A single slow/spiky frame can move the camera - horizontally down a slope via
    // deltaCameraPOS (speed * deltaTime), or vertically via gravity (verticalVelocity * deltaTime
    // / 10, matching the integration in CameraController::Update) - further than that fixed
    // distance in one step, which flips isGrounded false for a frame and produces a stutter.
    // Padding the tolerance by this frame's worst-case movement keeps grounding stable regardless
    // of frame pacing.
    float dt = static_cast<float>(deltaTime);
    float maxHorizontalStep = state.cameraSpeed * dt;
    float maxVerticalStep = std::abs(state.verticalVelocity) * dt / 10.f;
    float groundTolerance = state.headHeight + maxHorizontalStep + maxVerticalStep;

    for (const auto& candidate : candidates) {
        RayData rayData = RayData{};
        rayData.origin = position;
        rayData.origin.y += 50.f;
        rayData.direction = glm::vec3(0.f, -1.f, 0.f);

        const TriangleData& triangleData = Triangles.get(candidate);

        auto result = Ray::intersectTriangle(rayData, triangleData);

        if (result.collided &&
            glm::length(position - result.contactPoint.position) <= groundTolerance) {
            glm::vec3 finalPosition = result.contactPoint.position;
            finalPosition.y += state.headHeight -
                               state.headHeight / 10.f;  // less than full head height to not
                                                         // separate so far that isGrounded == false
            return {finalPosition, true};
        }
    }

    return {position, false};
}

bool KinematicResolver::checkIsGrounded(const glm::vec3& normal) {
    return glm::dot(normal, glm::vec3(0, 1, 0)) > .7f;
}