#include "KinematicResolver.hpp"

#include "collision/shapes/Ray.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"
#include "environment/TriangleManager.hpp"

ResolvedConstraint KinematicResolver::resolveCollisionConstraint(
    glm::vec3 position, const std::vector<uint32_t>& candidates, const CameraState& state) {
    bool isGrounded = false;

    if (candidates.size() == 0) {
        return {position, false};
    }

    for (const auto& candidate : candidates) {
        RayData rayData = RayData{};
        rayData.origin = position;
        rayData.origin.y += 50.f;
        rayData.direction = glm::vec3(0.f, -1.f, 0.f);

        const TriangleData& triangleData = Triangles.get(candidate);

        auto result = Ray::intersectTriangle(rayData, triangleData);

        if (result.collided &&
            glm::length(position - result.contactPoint.position) <= state.headHeight) {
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