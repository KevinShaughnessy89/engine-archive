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

void CollisionManager::init() {
    initDispatch();
}

std::vector<ContactManifold> CollisionManager::checkIntersectionsAtPoint(
    const glm::vec3& position, const ShapeData& incidentVolume) {
    std::vector<ContactManifold> results;
    std::vector<entt::entity> aggregateCandidates;

    std::cout << "[CollisionManager] checkIntersectionsAtPoint called at (" << position.x << ", "
              << position.y << ", " << position.z << ")" << std::endl;

    std::vector<entt::entity> staticCandidates =
        Chunks.getTerrainAt(position)->collisionGrid.getAdjacentObjects(position);
    std::cout << "[CollisionManager] staticCandidates count: " << staticCandidates.size()
              << std::endl;

    auto view = Registry.view<Velocity, ShapeData>();
    std::cout << "[CollisionManager] dynamic candidates count: "
              << std::distance(view.begin(), view.end()) << std::endl;

    aggregateCandidates.insert(aggregateCandidates.end(), staticCandidates.begin(),
                               staticCandidates.end());

    for (auto& candidate : view) {
        aggregateCandidates.push_back(candidate);
    }

    std::cout << "[CollisionManager] total aggregateCandidates: " << aggregateCandidates.size()
              << std::endl;

    for (auto candidate : aggregateCandidates) {
        ShapeData& shapeData = Registry.get<ShapeData>(candidate);
        CollisionResult result = checkIntersection(shapeData, incidentVolume);
        std::cout << "[CollisionManager] candidate " << (uint32_t)candidate
                  << " collided: " << result.collided << std::endl;
        if (result.collided) {
            results.push_back(populateManifold(incidentVolume, shapeData, result));
        }
    }

    std::cout << "[CollisionManager] returning " << results.size() << " manifolds" << std::endl;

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

void CollisionManager::initDispatch() {
    // As long as first template type matches the static functions class these will be in order
    registerDetectionFn<SphereData, SphereData>(Sphere::collideWithSphere);
    registerDetectionFn<SphereData, OBBData>(Sphere::collideWithOBB);
    registerDetectionFn<SphereData, TriangleData>(Sphere::collideWithTriangle);

    registerDetectionFn<OBBData, SphereData>(OBB::collideWithSphere);
    registerDetectionFn<OBBData, OBBData>(OBB::collideWithOBB);
    registerDetectionFn<OBBData, TriangleData>(OBB::collideWithTriangle);

    registerDetectionFn<TriangleData, SphereData>(Triangle::collideWithSphere);
    registerDetectionFn<TriangleData, OBBData>(Triangle::collideWithOBB);
    registerDetectionFn<TriangleData, TriangleData>(Triangle::collideWithTriangle);

    registerManifoldFn<SphereData, SphereData>(Sphere::populateContactManifoldWithSphere);
    registerManifoldFn<SphereData, OBBData>(Sphere::populateContactManifoldWithOBB);
    registerManifoldFn<SphereData, TriangleData>(Sphere::populateContactManifoldWithTriangle);

    registerManifoldFn<OBBData, SphereData>(OBB::populateContactManifoldWithSphere);
    registerManifoldFn<OBBData, OBBData>(OBB::populateContactManifoldWithOBB);
    registerManifoldFn<OBBData, TriangleData>(OBB::populateContactManifoldWithTriangle);

    registerManifoldFn<TriangleData, SphereData>(Triangle::populateContactManifoldWithSphere);
    registerManifoldFn<TriangleData, OBBData>(Triangle::populateContactManifoldWithOBB);
    registerManifoldFn<TriangleData, TriangleData>(Triangle::populateContactManifoldWithTriangle);
}

CollisionResult CollisionManager::checkIntersection(const ShapeData& objectA,
                                                    const ShapeData& objectB) {
    return std::visit(
        [&](const auto& a, const auto& b) -> CollisionResult {
            auto key = std::make_pair(std::type_index(typeid(a)), std::type_index(typeid(b)));
            auto it = detectionDispatch.find(key);
            if (it == detectionDispatch.end())
                throw std::runtime_error("No collision handler registered for these types");
            return it->second(objectA, objectB);
        },
        objectA.data, objectB.data);

    // if (result->collided) {
    //     return result;
    //     ContactManifold newManifold = std::make_unique<ContactManifold>(objectA, objectB);
    //     newManifold->update(result, contactResolver);
    //     return newManifold;
    // } else {
    //     return nullptr;
    // }
}

ContactManifold CollisionManager::populateManifold(const ShapeData& objectA,
                                                   const ShapeData& objectB,
                                                   CollisionResult result) {
    ContactManifold manifold(objectA.owner, objectB.owner);

    std::visit(
        [&](const auto& a, const auto& b) -> void {
            auto key = std::make_pair(std::type_index(typeid(a)), std::type_index(typeid(b)));
            auto it = manifoldDispatch.find(key);
            if (it == manifoldDispatch.end())
                throw std::runtime_error("No collision handler registered for these types");
            return it->second(objectA, objectB, manifold, result, contactResolver);
        },
        objectA.data, objectB.data);

    return manifold;
}