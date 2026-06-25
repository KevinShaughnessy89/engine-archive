#include "KinematicResolver.hpp"
#include "ContactManifold.hpp"

ResolvedConstraint KinematicResolver::resolveCollisionConstraint(
        glm::vec3 position, glm::vec3 velocity, const std::vector<ContactManifoldPtr>& manifolds
    ){

        if (manifolds.size() == 1 && manifolds[0] == nullptr) {
            return {glm::vec3(std::numeric_limits<float>::infinity()), glm::vec3(std::numeric_limits<float>::infinity()), false};
        }   // return a junk value to make this result explicit
        
        bool isGrounded = false;

        for (const auto& manifold : manifolds) {
            for (auto contact : manifold->contacts) {
                position += contact->normal * contact->penetrationDepth;

                // remove velocity into surface
                float vn = glm::dot(velocity, contact->normal);
                if (vn < 0)
                    velocity -= vn * contact->normal;

                if (checkIsGrounded(contact->normal) == false) isGrounded = false;
            }
        }

        return {position, velocity, isGrounded};
}

bool KinematicResolver::checkIsGrounded(const glm::vec3& normal) {
    return glm::dot(normal, glm::vec3(0,1,0)) < .8f;
}