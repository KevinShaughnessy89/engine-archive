#include "CameraController.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "CameraConstants.hpp"
#include "collision/CollisionManager.hpp"
#include "collision/shapes/ColliderFactory.hpp"
#include "components/collision/ShapeData.hpp"
#include "components/rendering/CameraState.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"

entt::entity CameraController::activeCamera = entt::null;

void CameraController::Update(double deltaTime) {
    float stopThreshold = 0.01f;
    float lerpFactor = 150.f;

    static int framesSinceGrounded = 0;

    auto view = Registry.view<CameraState>();

    for (auto& cameraEntity : view) {
        auto& state = Registry.get<CameraState>(cameraEntity);

        glm::quat yawQuat = glm::angleAxis(state.yaw, CameraConstants::WORLD_UP_AXIS);

        glm::vec3 localRight = glm::rotate(yawQuat, CameraConstants::WORLD_RIGHT_AXIS);

        glm::quat pitchQuat = glm::angleAxis(state.pitch, localRight);

        state.orientation = glm::normalize(pitchQuat * yawQuat);

        state.cameraForward =
            glm::normalize(glm::rotate(state.orientation, CameraConstants::WORLD_FORWARD_AXIS));

        state.cameraRight =
            glm::normalize(glm::rotate(state.orientation, CameraConstants::WORLD_RIGHT_AXIS));

        state.cameraUp = glm::normalize(glm::cross(state.cameraRight, state.cameraForward));

        if (state.cameraMode == CameraMode::FIXED) {
            if (state.modeChangedFlag) {
                state.isGrounded = false;
                state.wasGrounded = false;
                state.modeChangedFlag = false;
            }

            if (!state.isGrounded) {
                state.wasGrounded = false;
                state.verticalVelocity += CameraConstants::gravity * (deltaTime / 10);
                state.verticalVelocity =
                    std::clamp(state.verticalVelocity, CameraConstants::terminalVelocity, 0.0f);
                state.cameraTarget.y =
                    state.cameraPosition.y + state.verticalVelocity * (deltaTime / 10);
            }

            if (state.isGrounded && state.wasGrounded) {
                state.cameraTarget = state.cameraPosition + state.deltaCameraPOS;
            }

            if (state.isGrounded && !state.wasGrounded) {
                state.verticalVelocity = 0.0f;
                state.cameraTarget = state.cameraPosition;
                state.wasGrounded = true;
            }

            CandidateSet candidates = Collision.getCandidates(state.cameraTarget);

            std::vector<uint32_t> combinedCandidates;
            for (auto entity : candidates.dynamicCandidates) {
                combinedCandidates.push_back(static_cast<uint32_t>(entity));
            }
            combinedCandidates.insert(combinedCandidates.end(),
                                      candidates.triangleCandidates.begin(),
                                      candidates.triangleCandidates.end());

            ResolvedConstraint resolvedConstraint = KinematicResolver::resolveCollisionConstraint(
                state.cameraTarget, combinedCandidates, state, deltaTime);

            state.isGrounded = resolvedConstraint.isGrounded;
            glm::vec3 diff = resolvedConstraint.position - state.cameraPosition;

            if (glm::dot(diff, diff) > stopThreshold * stopThreshold) {
                float alpha = 1.0f - std::exp(-lerpFactor * deltaTime);
                state.cameraPosition += diff * alpha;
            } else {
                state.cameraPosition = resolvedConstraint.position;
            }
        } else if (state.cameraMode == CameraMode::FREE) {
            state.cameraPosition += state.deltaCameraPOS;
            state.cameraTarget = state.cameraPosition;
            if (state.modeChangedFlag) state.modeChangedFlag = false;
        }

        // if (state.cameraPosition == state.previousPosition) {
        //     std::cout << "Camera Position: " << glm::to_string(state.cameraPosition) <<
        //     std::endl;
        // }

        state.cameraLookAt = state.cameraPosition + state.cameraForward;
        state.cameraVelocity = (state.cameraPosition - state.previousPosition) / float(deltaTime);
        state.cameraSphere.currentCenter = state.cameraPosition;
        if (state.previousPosition != state.cameraPosition)
            state.previousPosition = state.cameraPosition;
        state.deltaCameraPOS = glm::vec3(0.0f);
    }
}

void CameraController::init() {
    auto cameraEntity = Registry.create();
    Registry.emplace<CameraState>(cameraEntity);
    activeCamera = cameraEntity;
}

CameraState& CameraController::getCameraState(entt::entity cameraEntity) {
    return Registry.get<CameraState>(cameraEntity);
}