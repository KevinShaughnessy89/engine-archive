#pragma onc

#include "collision/ContactManifold.hpp"
#include "collision/ContactResolver.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/PrecompiledHeader.hpp"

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
    std::vector<ContactManifold> checkDynamicIntersections(
        std::vector<entt::entity> dynamicObjects);
    std::vector<ContactManifold> checkStaticGeometryIntersections(
        std::vector<entt::entity> dynamicObjects);
    CollisionResult checkIntersection(const ShapeData& objectA, const ShapeData& objectB);
    ContactManifold populatManifold(CollisionResult result, const ShapeData& objectA,
                                    const ShapeData& objectB);
    std::vector<ContactManifold> checkIntersectionsAtPoint(const glm::vec3& position,
                                                           const ShapeData& incidentVolume);
    void processCollisions(float duration);

    std::unordered_map<entt::entity, ContactManifold> thisFrameCollisions;

   private:
};