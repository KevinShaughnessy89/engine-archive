#include "KinematicResolver.hpp"

#include "ContactManifold.hpp"
#include "collision/ContactPoint.hpp"
#include "components/rendering/CameraState.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"

ResolvedConstraint KinematicResolver::resolveCollisionConstraint(
    glm::vec3 position, const std::vector<ContactManifold>& manifolds) {
    bool isGrounded = false;

    if (manifolds.size() == 0) return {position, false};

    glm::vec3 correction = glm::vec3(0.f);
    int count = 0;
    for (const auto& manifold : manifolds) {
        for (auto contact : manifold.contacts) {
            correction += contact.normal * contact.penetrationDepth;
            // std::cout << "Correction: " << glm::to_string(correction) << std::endl;
            if (checkIsGrounded(contact.normal) == true) isGrounded = true;
            count++;
        }
    }

    position += correction / (float)count;

    return {position, isGrounded};
}

bool KinematicResolver::checkIsGrounded(const glm::vec3& normal) {
    return glm::dot(normal, glm::vec3(0, 1, 0)) > .7f;
}