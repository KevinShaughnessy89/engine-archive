#include "KinematicResolver.hpp"

ResolvedConstraint KinematicResolver::resolveCollisionConstraint(
        glm::vec3 position, glm::vec3 velocity, std::vector<std::shared_ptr<ContactManifold>>& manifold
    ){
        for (auto contact : manifold.contactPoints) {
            position += contact.normal * contact.penetrationDepth;

            // remove velocity into surface
            float vn = dot(velocity, contact.normal);
            if (vn < 0)
                velocity -= vn * contact.normal;
        }

        return {position, velocity};
}