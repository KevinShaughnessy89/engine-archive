#pragma once

#include "CollisionVisitor.hpp"
#include "collision/ContactManifold.hpp"
#include "collision/ContactResolver.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/PrecompiledHeader.hpp"
#include "environment/HeightMapGenerator.hpp"

class PhysicsManager;
struct ContactPoint;
class OctTree;
// struct OctTree::Node;
struct CollisionResult;
class ContactManifold;

class CollisionManager {
   public:
    CollisionManager() {}
    ContactResolver contactResolver;
    HeightMapGenerator heightMapGenerator;
    std::vector<ContactManifold> checkDynamicIntersections(
        std::vector<entt::entity> dynamicObjects);
    void processHeightMapCollisions(std::vector<entt::entity> dynamicObjects, float duration);
    CollisionResult checkIntersection(const ShapeData& objectA, const ShapeData& objectB);
    ContactManifold populatManifold(CollisionResult result, const ShapeData& objectA,
                                    const ShapeData& objectB);
    std::vector<entt::entity> getCandidates(const glm::vec3& position);
    std::vector<ContactManifold> checkIntersectionsAtPoint(const glm::vec3& position,
                                                           const ShapeData& incidentVolume);
    std::vector<ContactManifold> checkIntersectionsFromCandidates(
        const std::vector<entt::entity>& candidates, const ShapeData& incidentVolume);
    void processCollisions(float duration);
    ContactManifold populateManifold(const ShapeData& objectA, const ShapeData& objectB,
                                     CollisionResult result);

    std::unordered_map<entt::entity, ContactManifold> thisFrameCollisions;
};