#include "KinematicResolver.hpp"

#include "ContactManifold.hpp"
#include "collision/ContactPoint.hpp"
#include "components/rendering/CameraState.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"


ResolvedConstraint KinematicResolver::resolveCollisionConstraint(
    glm::vec3 position, glm::vec3 velocity, const std::vector<ContactManifold>& manifolds) {
    bool isGrounded = true;

    if (manifolds.size() == 0) return {position, velocity, false};

    for (const auto& manifold : manifolds) {
        for (auto contact : manifold.contacts) {
            position += contact.normal * contact.penetrationDepth;

            // remove velocity into surface
            float vn = glm::dot(velocity, contact.normal);
            if (vn < 0) velocity -= vn * contact.normal;

            if (checkIsGrounded(contact.normal) == false) isGrounded = false;
        }
    }

    return {position, velocity, isGrounded};
}

bool KinematicResolver::checkIsGrounded(const glm::vec3& normal) {
    return glm::dot(normal, glm::vec3(0, 1, 0)) < .8f;
}