#include "CollisionManager.hpp"

#include "collision/CollisionResult.hpp"
#include "collision/ContactManifold.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/Triangle.hpp"
#include "components/collision/ShapeData.hpp"
#include "components/physics/JustCreated.hpp"
#include "components/physics/PhysicsComponents.hpp"
#include "core/CommandBuffer.hpp"
#include "core/Core.hpp"
#include "core/Game.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/ChunkManager.hpp"

std::vector<entt::entity> CollisionManager::getCandidates(const glm::vec3& position) {
    std::vector<entt::entity> aggregateCandidates;

    std::vector<entt::entity> staticCandidates =
        Chunks.getTerrainAt(position)->collisionGrid.getAdjacentObjects(position);

    auto view = Registry.view<Velocity, ShapeData>();

    aggregateCandidates.insert(aggregateCandidates.end(), staticCandidates.begin(),
                               staticCandidates.end());

    for (auto& candidate : view) {
        if (Registry.all_of<JustCreated>(candidate)) continue;
        aggregateCandidates.push_back(candidate);
    }

    return aggregateCandidates;
}

std::vector<ContactManifold> CollisionManager::checkIntersectionsAtPoint(
    const glm::vec3& position, const ShapeData& incidentVolume) {
    return checkIntersectionsFromCandidates(getCandidates(position), incidentVolume);
}

std::vector<ContactManifold> CollisionManager::checkIntersectionsFromCandidates(
    const std::vector<entt::entity>& candidates, const ShapeData& incidentVolume) {
    std::vector<ContactManifold> results;

    for (auto candidate : candidates) {
        ShapeData& shapeData = Registry.get<ShapeData>(candidate);
        CollisionResult result = checkIntersection(shapeData, incidentVolume);
        if (result.collided) {
            results.push_back(populateManifold(incidentVolume, shapeData, result));
        }
    }
    return results;
}

std::vector<ContactManifold> CollisionManager::checkStaticGeometryIntersections(
    std::vector<entt::entity> dynamicObjects) {
    std::vector<ContactManifold> results;

    for (auto dynamicEntity : dynamicObjects) {
        Position position = Registry.get<Position>(dynamicEntity);
        ShapeData& dynamicShape = Registry.get<ShapeData>(dynamicEntity);

        auto* terrain = Chunks.getTerrainAt(position.current);
        if (!terrain) {
            continue;
        }

        std::vector<entt::entity> staticCandidates =
            terrain->collisionGrid.getAdjacentObjects(position.current);

        // Every colliding triangle for this entity is folded into one manifold (up to
        // ContactManifold::maxContacts) instead of one manifold per triangle. Resolving each
        // overlapping triangle as its own independent impulse call let a resting object pick up
        // a stacked velocity kick from every triangle under it in the same tick, which could push
        // it past the resting-impulse clamp mid-tick and blow up.
        bool hasManifold = false;
        ContactManifold manifold;

        for (auto staticEntity : staticCandidates) {
            if (staticEntity == dynamicEntity) continue;

            ShapeData& staticShape = Registry.get<ShapeData>(staticEntity);

            CollisionResult result = checkIntersection(dynamicShape, staticShape);
            if (result.collided) {
                if (!hasManifold) {
                    manifold = ContactManifold(staticShape.owner, dynamicShape.owner);
                    hasManifold = true;
                }
                std::visit(ManifoldVisitor{manifold, result}, staticShape.data, dynamicShape.data);
            }
        }

        if (hasManifold) {
            results.push_back(manifold);
        }
    }

    return results;
}

std::vector<ContactManifold> CollisionManager::checkDynamicIntersections(
    std::vector<entt::entity> dynamicObjects) {
    std::vector<ContactManifold> results;

    for (auto entityA : dynamicObjects) {
        for (auto entityB : dynamicObjects) {
            if (entityA == entityB) continue;

            ShapeData& shapeA = Registry.get<ShapeData>(entityA);
            ShapeData& shapeB = Registry.get<ShapeData>(entityB);

            CollisionResult result = checkIntersection(shapeA, shapeB);
            if (result.collided) {
                results.push_back(populateManifold(shapeA, shapeB, result));
            }
        }
    }

    return results;
}

void CollisionManager::processCollisions(float duration) {
    auto view = Registry.view<Velocity, ShapeData>();

    std::vector<entt::entity> dynamicObjects;
    for (auto entity : view) {
        if (Registry.all_of<JustCreated>(entity)) continue;
        dynamicObjects.push_back(entity);
    }

    std::vector<ContactManifold> staticResults = checkStaticGeometryIntersections(dynamicObjects);
    std::vector<ContactManifold> dynamicResults = checkDynamicIntersections(dynamicObjects);

    std::vector<ContactManifold> results;
    results.insert(results.end(), staticResults.begin(), staticResults.end());
    results.insert(results.end(), dynamicResults.begin(), dynamicResults.end());

    for (const auto& manifold : results) {
        contactResolver.resolveCollisionImpulse(manifold, duration, manifold.a, manifold.b);
    }
}

CollisionResult CollisionManager::checkIntersection(const ShapeData& objectA,
                                                    const ShapeData& objectB) {
    return std::visit(CollisionVisitor{}, objectA.data, objectB.data);
}

ContactManifold CollisionManager::populateManifold(const ShapeData& objectA,
                                                   const ShapeData& objectB,
                                                   CollisionResult result) {
    ContactManifold manifold(objectA.owner, objectB.owner);

    std::visit(ManifoldVisitor{manifold, result}, objectA.data, objectB.data);

    return manifold;
}