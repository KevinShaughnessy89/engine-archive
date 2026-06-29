#include "CameraController.hpp"

#include <algorithm>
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
    float lerpFactor = 0.1f;

    auto view = Registry.view<CameraState>();

    for (auto& cameraEntity : view) {
        auto& state = Registry.get<CameraState>(cameraEntity);
        auto& shapeData = Registry.get<ShapeData>(cameraEntity);

        glm::vec3 desiredCameraVelocity = state.cameraVelocity;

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
            if (!state.isGrounded) {
                state.wasGrounded = false;
                state.verticalVelocity += CameraConstants::gravity * (deltaTime / 10);
                state.verticalVelocity =
                    std::clamp(state.verticalVelocity, CameraConstants::terminalVelocity, 0.0f);

                state.cameraTarget.y =
                    state.cameraPosition.y + state.verticalVelocity * (deltaTime / 10);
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

                desiredCameraVelocity =
                    (state.cameraTarget - state.previousPosition) / static_cast<float>(deltaTime);
            }

            std::vector<ContactManifold> manifolds =
                Collision.checkIntersectionsAtPoint(state.cameraTarget, shapeData);

            ResolvedConstraint resolvedConstraint = KinematicResolver::resolveCollisionConstraint(
                state.cameraTarget, desiredCameraVelocity, manifolds);

            if (resolvedConstraint.isGrounded == false) {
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

        } else if (state.cameraMode == CameraMode::FREE) {
            state.cameraPosition += state.deltaCameraPOS;
            state.cameraTarget = state.cameraPosition;
        }

        state.cameraLookAt = state.cameraPosition + state.cameraForward;
        state.previousPosition = state.cameraPosition;
        state.deltaCameraPOS = glm::vec3(0.0f);
    }
}

void CameraController::init() {
    auto cameraEntity = Registry.create();
    Registry.emplace<CameraState>(cameraEntity);
    auto& shapeData = Registry.emplace<ShapeData>(cameraEntity);
    shapeData.data = ColliderFactory::addSphere(Registry, cameraEntity);
    auto& sphereData = std::get<SphereData>(shapeData.data);
    sphereData.radius = 1.5f;
    sphereData.currentCenter = glm::vec3(0, 15, 0);

    activeCamera = cameraEntity;
}

CameraState& CameraController::getCameraState(entt::entity cameraEntity) {
    return Registry.get<CameraState>(cameraEntity);
}