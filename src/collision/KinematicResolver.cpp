#include "KinematicResolver.hpp"

ResolvedConstraint KinematicResolver::resolveCollisionConstraint(
        glm::vec3 position, glm::vec3 velocity, std::vector<ContactManifoldPtr>& manifold
    ){

        if (manifold.size == 1 && manifold[0] == nullptr) {
            return {glm::vec3(std::numeric_limits<float>::infinity()), glm::vec3(std::numeric_limits<float>::infinity()), false}
        }   // return a junk value to make this result explicit
        
        bool isGrounded = false;

        for (auto contact : manifold.contactPoints) {
            position += contact.normal * contact.penetrationDepth;

            // remove velocity into surface
            float vn = dot(velocity, contact.normal);
            if (vn < 0)
                velocity -= vn * contact.normal;

            if (checkIsGrounded(manifold.normal) == false) isGrounded = false;
        }

        return {position, velocity, isGrounded};
}

bool checkIsGrounded(const glm::vec3& normal) {
    return glm::dot(normal, glm::vec(0,1,0) < .8f);
}