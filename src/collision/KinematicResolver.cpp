#include "KinematicResolver.hpp"

#include "collision/shapes/Ray.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"

ResolvedConstraint KinematicResolver::resolveCollisionConstraint(
    glm::vec3 position, const std::vector<entt::entity>& candidates, const CameraState& state) {
    bool isGrounded = false;

    if (candidates.size() == 0) {
        return {position, false};
    }

    for (const auto& candidate : candidates) {
        RayData rayData = RayData{};
        rayData.origin = position;
        rayData.origin.y += 50.f;
        rayData.direction = glm::vec3(0.f, -1.f, 0.f);
        auto& shapeData = Registry.get<ShapeData>(candidate);
        auto& triangleData = std::get<TriangleData>(shapeData.data);
        auto result = Ray::intersectTriangle(rayData, triangleData);
        if (result.collided &&
            glm::length(position - result.contactPoint.position) <= state.sphereRadius * 1.05) {
            glm::vec3 finalPosition = result.contactPoint.position;
            finalPosition.y +=
                state.sphereRadius -
                state.sphereRadius / 4.f;  // less than full sphere radius to not separate so far
                                           // that isGrounded == false
            return {finalPosition, true};
        }
    }

    return {position, false};
}

bool KinematicResolver::checkIsGrounded(const glm::vec3& normal) {
    return glm::dot(normal, glm::vec3(0, 1, 0)) > .7f;
}