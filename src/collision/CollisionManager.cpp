#include "CollisionManager.hpp"

#include "collision/CollisionResult.hpp"
#include "collision/ContactManifold.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/Triangle.hpp"
#include "components/collision/ShapeData.hpp"
#include "components/physics/PhysicsComponents.hpp"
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
        aggregateCandidates.push_back(candidate);
    }

    return aggregateCandidates;
}

std::vector<ContactManifold> CollisionManager::checkIntersectionsAtPoint(
    const glm::vec3& position, const ShapeData& incidentVolume) {
    return checkIntersectionsAtPoint(getCandidates(position), incidentVolume);
}

std::vector<ContactManifold> CollisionManager::checkIntersectionsAtPoint(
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
        Position& position = Registry.get<Position>(dynamicEntity);
        ShapeData& dynamicShape = Registry.get<ShapeData>(dynamicEntity);

        std::vector<entt::entity> staticCandidates =
            Chunks.getTerrainAt(position.current)
                ->collisionGrid.getAdjacentObjects(position.current);

        for (auto staticEntity : staticCandidates) {
            ShapeData& staticShape = Registry.get<ShapeData>(staticEntity);
            CollisionResult result = checkIntersection(dynamicShape, staticShape);
            if (result.collided)
                results.push_back(populateManifold(staticShape, dynamicShape, result));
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
            if (result.collided) results.push_back(populateManifold(shapeA, shapeB, result));
        }
    }

    return results;
}

void CollisionManager::processCollisions(float duration) {
    auto view = Registry.view<Velocity, ShapeData>();

    std::vector<entt::entity> dynamicObjects;
    for (auto entity : view) {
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

    std::visit(ManifoldVisitor{manifold, result, this->contactResolver}, objectA.data,
               objectB.data);

    return manifold;
}