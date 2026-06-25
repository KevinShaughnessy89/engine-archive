#include "core/PrecompiledHeader.hpp"
#include "CollisionManager.hpp"
#include "core/EventManager.hpp"
#include "collision/ContactManifold.hpp"
#include "core/Core.hpp"
#include "core/Game.hpp"
#include "environment/StaticGeometrySource.hpp"
#include "physics/DynamicObject.hpp"
#include "physics/StaticObject.hpp"
#include "CollisionPair.hpp"
#include "core/WorldObjects.hpp"
#include "BroadphaseCandidatePair.hpp"
#include "core/WorldObjectProvider.hpp"

std::vector<ContactManifoldPtr> CollisionManager::checkIntersectionsAtPoint(const glm::vec3& position, CollisionShapePtr incidentVolume) {

    std::vector<CollisionObjectPtr> candidates = WorldObjectProvider.getAllObjectsInVolume(position, boundingVolume);

    std::vector<ContactManifoldPtr> results(1, nullptr);

    for (auto object : candidates) {
        ContactManifoldPtr result = checkIntersections(object->boundingVolume, incidentVolume);
        if (result != nullptr) results.push_back(result)
    }

    return results;
}


std::vector<ContactManifoldPtr> CollisionManager::checkStaticGeometryIntersections(
    std::vector<CollisionGeometryCandidatePair> aggregateObjects) {

    std::vector<ContactManifoldPtr> results;

    for (const auto& candidate : aggregateObjects) {
        auto dynamicObject = candidate.dynamicObject.get();
        auto staticGeometryVector = candidate.staticGeometry;

        for (const auto& staticObjectPointer : staticGeometryVector) {
            auto staticObject = staticObjectPointer.get();
            ContactManifoldPtr result = checkIntersection(dynamicObject->boundingVolume, staticObject->boundingVolume);
            if (result != nullptr) results.push_back(result);
        }
    }

    return results;
}



std::vector<ContactManifoldPtr> CollisionManager::checkDynamicIntersections(
    std::vector<CollisionObjectPtr> aggregateObjects) {

    std::vector<ContactManifoldPtr> results;

    for (auto objectA : aggregateObjects) {
        for (auto objectB : aggregateObjects) {
            auto objectA = objectA.get();
            auto objectB = objectB.get();
            
            if (objectA == objectB) continue;

            CollisionResultPtr result = objectA->collideWith(objectB);

            if (result != nullptr) results.push_back(result);        
        }
    }

    return results;
}


CollisionResultPtr CollisionManager::checkIntersection(CollisionShapePtr objectAPtr, CollisionShapePtr objectBPtr) {
    auto objectA = objectAPtr.get();
    auto objectB = objectBPtr.get();

    CollisionResultPtr result = objectA->collideWith(objectB);
    if (result->collided) {
        ContactManifoldPtr newManifold = std::make_unique<ContactManifold>(objectA, objectB);
        newManifold->update(result, contactResolver);
        return newManifold;
    } else {
        return nullptr;
    }
}

void CollisionManager::processCollisions(float duration) {

    SweepReturnVector aggregateObjects = WorldObjects.sweep();

    std::vector<ContactManifoldPtr> results;

    for (auto sweepReturnPair : aggregateObjects) {
        
        auto staticGeometryPairs = sweepReturnPair.first;
        auto dynamicObjects = sweepReturnPair.second;

        std::vector<ContactManifoldPtr> staticIntersectionResults = checkStaticGeometryIntersections(staticGeometryPairs);
        std::vector<ContactManifoldPtr> dynamicIntersectionResults = checkDynamicIntersections(dynamicObjects);

        results.insert(results.end(), staticIntersectionResults.begin(), staticIntersectionResults.end());
        results.insert(results.end(), dynamicIntersectionResults.begin(), dynamicIntersectionResults.end());
    }

    for (const auto& manifold : results) {
        contactResolver.resolveCollisionImpulse(*manifold, duration);
    }
}