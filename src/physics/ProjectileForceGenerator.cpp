#include "core/PrecompiledHeader.hpp"
#include "ProjectileForceGenerator.hpp"
#include "components/physics/Position.hpp"
#include "core/Core.hpp"
#include "PhysicsManager.hpp"

void ProjectileForceGenerator::updateForce(entt::registry& reg, entt::entity& e, float duration) {
    auto& position = reg.get<Position>(e);
    Physics.addForceAtPoint(e, position.value, projectileForce);
}