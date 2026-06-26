#include "CollisionManager.hpp"

#include "CollisionPair.hpp"
#include "collision/CollisionResult.hpp"
#include "collision/CollisionType.hpp"
#include "collision/ContactManifold.hpp"
#include "components/collision/ShapeData.hpp"
#include "components/physics/PhysicsComponents.hpp"
#include "core/Core.hpp"
#include "core/Game.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/EnvironmentManager.hpp"

std::vector<ContactManifold> CollisionManager::checkIntersectionsAtPoint(
    const glm::vec3& position, const ShapeData& incidentVolume) {
    std::vector<ContactManifold> results;
    std::vector<entt::entity> aggregateCandidates;
    std::vector<entt::entity> staticCandidates = Environment.getStaticGeometryAtPoint(position);

    // need an acceleration structure for dynamic objects
    auto view = Registry.view<Velocity, ShapeData>();

    aggregateCandidates.insert(aggregateCandidates.end(), staticCandidates.begin(),
                               staticCandidates.end());

    for (auto& candidate : view) {
        aggregateCandidates.push_back(candidate);
    }

    for (auto candidate : aggregateCandidates) {
        ShapeData& shapeData = Registry.get<ShapeData>(candidate);
        CollisionResult result = checkIntersection(shapeData, incidentVolume);
        if (result.collided)
            results.push_back(populateContactManifold(result, shapeData, incidentVolume));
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
            Environment.getStaticGeometryAtPoint(position.value);

        for (auto staticEntity : staticCandidates) {
            ShapeData& staticShape = Registry.get<ShapeData>(staticEntity);
            ContactManifold result = checkIntersection(dynamicShape, staticShape);
            if (result.size() > 0) results.push_back(result);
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

            ContactManifold result = checkIntersection(shapeA, shapeB);
            if (result.size() > 0) results.push_back(result);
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
        // TODO: resolve collision impulse
        // contactResolver.resolveCollisionImpulse(manifold, duration);
    }
}

std::unordered_map<int, std::unordered_map<int, Callback>> dispatch;

dispatch[CollisionType::Sphere][CollisionType::Sphere] = Sphere::collideWithSphere;
dispatch[CollisionType::Sphere][CollisionType::OBB] = Sphere::collideWithOBB;
dispatch[CollisionType::Sphere][CollisionType::Triangle] = Sphere::collideWithTriangle;

dispatch[CollisionType::OBB][CollisionType::Sphere] = OBB::collideWithSphere;
dispatch[CollisionType::OBB][CollisionType::OBB] = OBB::collideWithOBB;
dispatch[CollisionType::OBB][CollisionType::Triangle] = OBB::collideWithTriangle;

dispatch[CollisionType::Triangle][CollisionType::Sphere] = Triangle::collideWithSphere;
dispatch[CollisionType::Triangle][CollisionType::OBB] = Triangle::collideWithOBB;
dispatch[CollisionType::Triangle][CollisionType::Triangle] = Triangle::collideWithTriangle;

CollisionResult CollisionManager::checkIntersection(const ShapeData& objectA,
                                                    const ShapeData& objectB) {
    CollisionResult result;

    return dispatch[objectA.type][objectB.type];
    // if (result->collided) {
    //     return result;
    //     ContactManifold newManifold = std::make_unique<ContactManifold>(objectA, objectB);
    //     newManifold->update(result, contactResolver);
    //     return newManifold;
    // } else {
    //     return nullptr;
    // }
}

using ManifoldCallback = std::function<void(const ShapeData&, const ShapeData&, ContactManifold&,
                                            const CollisionResult&, ContactResolver&)>;

std::unordered_map<int, std::unordered_map<int, ManifoldCallback>> manifoldDispatch;

std::unordered_map<int, std::unordered_map<int, Callback>> manifoldDispatch;
manifoldDispatch[CollisionType::Sphere][CollisionType::Sphere] =
    [](const ShapeData& a, const ShapeData& b, ContactManifold& m, const CollisionResult& r,
       ContactResolver& cr) {
        Sphere::populateContactManifoldWithSphere(std::get<SphereData>(a.data),
                                                  std::get<SphereData>(b.data), m, r, cr);
    };

manifoldDispatch[CollisionType::Sphere][CollisionType::OBB] =
    [](const ShapeData& a, const ShapeData& b, ContactManifold& m, const CollisionResult& r,
       ContactResolver& cr) {
        Sphere::populateContactManifoldWithOBB(std::get<SphereData>(a.data),
                                               std::get<OBBData>(b.data), m, r, cr);
    };

manifoldDispatch[CollisionType::Sphere][CollisionType::Triangle] =
    [](const ShapeData& a, const ShapeData& b, ContactManifold& m, const CollisionResult& r,
       ContactResolver& cr) {
        Sphere::populateContactManifoldWithTriangle(std::get<SphereData>(a.data),
                                                    std::get<TriangleData>(b.data), m, r, cr);
    };

manifoldDispatch[CollisionType::OBB][CollisionType::Sphere] =
    [](const ShapeData& a, const ShapeData& b, ContactManifold& m, const CollisionResult& r,
       ContactResolver& cr) {
        OBB::populateContactManifoldWithSphere(std::get<OBBData>(a.data),
                                               std::get<SphereData>(b.data), m, r, cr);
    };

manifoldDispatch[CollisionType::OBB][CollisionType::OBB] =
    [](const ShapeData& a, const ShapeData& b, ContactManifold& m, const CollisionResult& r,
       ContactResolver& cr) {
        OBB::populateContactManifoldWithOBB(std::get<OBBData>(a.data), std::get<OBBData>(b.data), m,
                                            r, cr);
    };

manifoldDispatch[CollisionType::OBB][CollisionType::Triangle] =
    [](const ShapeData& a, const ShapeData& b, ContactManifold& m, const CollisionResult& r,
       ContactResolver& cr) {
        OBB::populateContactManifoldWithTriangle(std::get<OBBData>(a.data),
                                                 std::get<TriangleData>(b.data), m, r, cr);
    };

manifoldDispatch[CollisionType::Triangle][CollisionType::Sphere] =
    [](const ShapeData& a, const ShapeData& b, ContactManifold& m, const CollisionResult& r,
       ContactResolver& cr) {
        Triangle::populateContactManifoldWithSphere(std::get<TriangleData>(a.data),
                                                    std::get<SphereData>(b.data), m, r, cr);
    };

manifoldDispatch[CollisionType::Triangle][CollisionType::OBB] =
    [](const ShapeData& a, const ShapeData& b, ContactManifold& m, const CollisionResult& r,
       ContactResolver& cr) {
        Triangle::populateContactManifoldWithOBB(std::get<TriangleData>(a.data),
                                                 std::get<OBBData>(b.data), m, r, cr);
    };

manifoldDispatch[CollisionType::Triangle][CollisionType::Triangle] =
    [](const ShapeData& a, const ShapeData& b, ContactManifold& m, const CollisionResult& r,
       ContactResolver& cr) {
        Triangle::populateContactManifoldWithTriangle(std::get<TriangleData>(a.data),
                                                      std::get<TriangleData>(b.data), m, r, cr);
    };
ContactManifold populatManifold(CollisionResult result, const ShapeData& objectA,
                                const ShapeData& objectB) {
}