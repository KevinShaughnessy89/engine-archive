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
        auto& shapeData = Registry.get<ShapeData>(cameraEntity);
        auto& sphereData = std::get<SphereData>(shapeData.data);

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

            std::vector<entt::entity> candidates = Collision.getCandidates(state.cameraTarget);

            ResolvedConstraint resolvedConstraint = KinematicResolver::resolveCollisionConstraint(
                state.cameraTarget, candidates, state);

            if (resolvedConstraint.isGrounded) {
                state.isGrounded = true;
                framesSinceGrounded = 0;
            }

            if (!resolvedConstraint.isGrounded) {
                state.isGrounded = false;
                state.cameraPosition = resolvedConstraint.position;
            }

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

        state.cameraLookAt = state.cameraPosition + state.cameraForward;
        state.cameraVelocity = (state.cameraPosition - state.previousPosition) / float(deltaTime);
        if (state.previousPosition != state.cameraPosition)
            std::cout << "Camera Position: " << glm::to_string(state.cameraPosition) << std::endl;
        state.previousPosition = state.cameraPosition;
        state.deltaCameraPOS = glm::vec3(0.0f);

        sphereData.currentCenter = state.cameraPosition;
    }
}

void CameraController::init() {
    auto cameraEntity = Registry.create();
    Registry.emplace<CameraState>(cameraEntity);
    auto& shapeData = Registry.emplace<ShapeData>(cameraEntity);
    shapeData.data = ColliderFactory::addSphere(Registry, cameraEntity);
    auto& sphereData = std::get<SphereData>(shapeData.data);
    sphereData.radius = 1.f;

    activeCamera = cameraEntity;
}

CameraState& CameraController::getCameraState(entt::entity cameraEntity) {
    return Registry.get<CameraState>(cameraEntity);
}