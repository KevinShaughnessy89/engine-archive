#include "core/PrecompiledHeader.hpp"
#include "GravityForceGenerator.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "core/Core.hpp"
#include "PhysicsManager.hpp"

void GravityForceGenerator::updateForce(entt::registry& reg, entt::entity& e, float duration) {
    auto& inverseMass = reg.get<InverseMass>(e);

    Physics.addForce(e, gravity.y / inverseMass.value);
}
