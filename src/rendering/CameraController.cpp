#include "CameraController.hpp"

#include <algorithm>
#include <vector>

#include "CameraConstants.hpp"
#include "collision/CollisionManager.hpp"
#include "components/collision/ShapeData.hpp"
#include "components/rendering/CameraState.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"


void CameraController::Update(double deltaTime) {
    float stopThreshold = 0.01f;
    float lerpFactor = 0.1f;

    auto view = Registry.view<CameraState>();
    auto entity = *view.begin();  // first entity in view

    auto& state = Registry.get<CameraState>(entity);
    auto& shapeData = Registry.get<ShapeData>(entity);

    glm::quat yawQuat = glm::angleAxis(state.yaw, CameraConstants::WORLD_UP_AXIS);

    glm::vec3 localRight = glm::rotate(yawQuat, CameraConstants::WORLD_RIGHT_AXIS);

    glm::quat pitchQuat = glm::angleAxis(state.pitch, localRight);

    state.orientation = glm::normalize(pitchQuat * yawQuat);

    state.cameraForward =
        glm::normalize(glm::rotate(state.orientation, CameraConstants::WORLD_FORWARD_AXIS));

    state.cameraRight =
        glm::normalize(glm::rotate(state.orientation, CameraConstants::WORLD_RIGHT_AXIS));

    state.cameraUp = glm::normalize(glm::cross(state.cameraRight, state.cameraForward));

    if (cameraMode == CameraMode::FIXED) {
        if (!state.isGrounded) {
            state.wasGrounded = false;
            state.verticalVelocity += CameraConstants::gravity * (deltaTime / 10);
            state.verticalVelocity =
                std::clamp(state.verticalVelocity, CameraConstants::terminalVelocity, 0.0f);

            state.cameraPosition.y += state.verticalVelocity * (deltaTime / 10);
            state.cameraTarget.y += state.verticalVelocity * (deltaTime / 10);
        }

        if (state.isGrounded && !state.wasGrounded) {
            state.verticalVelocity = 0.0f;
            state.cameraPosition.y += CameraConstants::headHeight;
            state.cameraTarget = state.cameraPosition;
            state.wasGrounded = true;
        }

        if (state.isGrounded && state.wasGrounded) {
            state.cameraTarget = state.cameraPosition + state.deltaCameraPOS;
            state.cameraTarget.y = state.cameraPosition.y;

            glm::vec3 desiredCameraVelocity =
                (state.cameraTarget - state.previousPosition) / static_cast<float>(deltaTime);

            std::vector<ContactManifold> manifolds =
                Collision.checkIntersectionsAtPoint(state.cameraTarget, shapeData);

            ResolvedConstraint resolvedConstraint = resolver.resolveCollisionConstraint(
                state.cameraTarget, desiredCameraVelocity, manifolds);

            if (resolvedConstraint.isGrounded == false) {
                state.isGrounded = false;

            } else if (resolvedConstraint.isGrounded == false) {
                state.isGrounded = false;
                state.cameraVelocity = resolvedConstraint.velocity;
                state.cameraPosition = resolvedConstraint.position;

            } else {
                glm::vec3 diff = resolvedConstraint.position - state.cameraPosition;

                if (glm::dot(diff, diff) > stopThreshold * stopThreshold) {
                    float alpha = 1.0f - std::exp(-lerpFactor * deltaTime);
                    state.cameraPosition += diff * alpha;
                } else {
                    state.cameraPosition = resolvedConstraint.position;
                }

                state.cameraVelocity = resolvedConstraint.velocity;
                state.isGrounded = resolvedConstraint.isGrounded;
            }
        }
    } else if (cameraMode == CameraMode::FREE) {
        state.cameraPosition += state.deltaCameraPOS;
    }

    state.cameraLookAt = state.cameraPosition + state.cameraForward;
    state.previousPosition = state.cameraPosition;
    state.deltaCameraPOS = glm::vec3(0.0f);
}