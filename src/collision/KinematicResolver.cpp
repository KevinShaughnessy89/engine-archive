#include "KinematicResolver.hpp"

#include "collision/shapes/Capsule.hpp"
#include "collision/shapes/Ray.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/Core.hpp"
#include "environment/ChunkManager.hpp"
#include "environment/TriangleManager.hpp"
#include "rendering/CameraConstants.hpp"

ResolvedConstraint KinematicResolver::resolveCollisionConstraint(
    glm::vec3 position, const std::vector<uint32_t>& candidates, const CameraState& state,
    double deltaTime) {
    // headHeight alone is a fixed-distance snap tolerance, so it only holds up at a steady frame
    // rate. A single slow/spiky frame can move the camera - horizontally down a slope via
    // deltaCameraPOS (speed * deltaTime), or vertically via gravity (verticalVelocity * deltaTime
    // / 10, matching the integration in CameraController::Update) - further than that fixed
    // distance in one step, which flips isGrounded false for a frame and produces a stutter.
    // Padding the tolerance by this frame's worst-case movement keeps grounding stable regardless
    // of frame pacing.
    float dt = static_cast<float>(deltaTime);
    float maxHorizontalStep = state.cameraSpeed * dt;
    float maxVerticalStep = std::abs(state.verticalVelocity) * dt / CameraConstants::gravity;
    float groundTolerance = state.headHeight + maxHorizontalStep + maxVerticalStep;

    // Terrain grounding bilerps the owning chunk's baked heightmap instead of raycasting
    // candidate triangles; negative distance (below ground) also snaps the camera back up.
    float terrainHeight;
    if (Chunks.sampleBakedHeight(position.x, position.z, terrainHeight) &&
        position.y - terrainHeight <= groundTolerance) {
        glm::vec3 finalPosition = position;
        finalPosition.y = terrainHeight + state.headHeight -
                          state.headHeight / 10.f;  // less than full head height to not
                                                    // separate so far that isGrounded == false
        return ResolvedConstraint{finalPosition, true};
    }

    auto tryGroundTriangle =
        [&](const TriangleData& triangleData) -> std::optional<ResolvedConstraint> {
        RayData rayData = RayData{};
        rayData.origin = position;
        rayData.origin.y += 50.f;
        rayData.direction = glm::vec3(0.f, -1.f, 0.f);

        auto result = Ray::intersectTriangle(rayData, triangleData);

        if (result.collided &&
            glm::length(position - result.contactPoint.position) <= groundTolerance) {
            glm::vec3 finalPosition = result.contactPoint.position;
            finalPosition.y += state.headHeight -
                               state.headHeight / 10.f;  // less than full head height to not
                                                         // separate so far that isGrounded == false
            return ResolvedConstraint{finalPosition, true};
        }

        return std::nullopt;
    };

    for (const auto& candidate : candidates) {
        entt::entity candidateEntity = static_cast<entt::entity>(candidate);

        if (Registry.valid(candidateEntity) && Registry.all_of<ShapeData>(candidateEntity)) {
            const ShapeData& shapeData = Registry.get<ShapeData>(candidateEntity);

            if (std::holds_alternative<TriangleData>(shapeData.data)) {
                if (auto resolved = tryGroundTriangle(std::get<TriangleData>(shapeData.data))) {
                    return *resolved;
                }
            } else if (std::holds_alternative<SphereData>(shapeData.data)) {
                // TODO: Ray vs Sphere grounding not yet implemented.
            } else if (std::holds_alternative<CapsuleData>(shapeData.data)) {
                const auto& capsuleData = std::get<CapsuleData>(shapeData.data);
                SphereData querySphere = state.cameraSphere;
                querySphere.currentCenter = position;
                auto result = Capsule::intersectWithSphere(capsuleData, querySphere);
                if (result.collided) {
                    glm::vec3 penetrationCorrect =
                        result.contactPoint.normal * result.contactPoint.penetrationDepth;
                    glm::vec3 finalPosition = position + penetrationCorrect;

                    return ResolvedConstraint{finalPosition, true};
                }
            } else if (std::holds_alternative<OBBData>(shapeData.data)) {
                // TODO: Ray vs OBB grounding not yet implemented.
            }
        }
        // Raw terrain triangle ids are no longer resolved here -- terrain grounding is handled
        // above via the chunk's baked heightmap.
    }

    return {position, false};
}

bool KinematicResolver::checkIsGrounded(const glm::vec3& normal) {
    return glm::dot(normal, glm::vec3(0, 1, 0)) > .7f;
}