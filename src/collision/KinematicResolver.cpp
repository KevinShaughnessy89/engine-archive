#include "KinematicResolver.hpp"

#include "collision/shapes/Ray.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"

ResolvedConstraint KinematicResolver::resolveCollisionConstraint(
    glm::vec3 position, const std::vector<entt::entity>& candidates, const CameraState& state) {
    bool isGrounded = false;

    if (candidates.size() == 0) {
        std::cout << "candidates size = 0" << std::endl;
        return {position, false};
    }
    glm::vec3 correction = glm::vec3(0.f);
    int count = 0;
    for (const auto& candidate : candidates) {
        RayData rayData = RayData{};
        rayData.origin = state.cameraTarget;
        rayData.origin.y += 50.f;
        auto& shapeData = Registry.get<ShapeData>(candidate);
        auto& triangleData = std::get<TriangleData>(shapeData.data);
        auto result = Ray::intersectTriangleStraightDown(rayData, triangleData);

        if (result.collided) {
            glm::vec3 finalPosition = result.contactPoint.position;
            finalPosition.y += state.sphereRadius;
            return {finalPosition, true};
        }
    }

    return {position, false};
}

bool KinematicResolver::checkIsGrounded(const glm::vec3& normal) {
    return glm::dot(normal, glm::vec3(0, 1, 0)) > .7f;
}