#pragma onc

#include "core/PrecompiledHeader.hpp"

class PhysicsManager;
struct ContactPoint;
class PhysicsObject;
class CollisionObject;
class OctTree;
// struct OctTree::Node;
class FixedRateClock;
struct CollisionResult;
class ContactManifold;

#include <atomic>
#include <condition_variable>
#include <deque>
#include <queue>
#include <thread>

#include "BroadphaseCandidatePair.hpp"
#include "collision/ContactResolver.hpp"
#include "CollisionAliases.hpp"

// Major use of shared_ptr might lead to runtime penalties, has a lot of overhead

class CollisionManager {
   public:
      CollisionManager() {}
      ContactResolver contactResolver;
      std::vector<ContactManifoldPtr> checkDynamicIntersections(std::vector<CollisionObjectPtr> aggregateObjects);
      std::vector<ContactManifoldPtr> checkStaticGeometryIntersections(std::vector<CollisionGeometryCandidatePair> aggregateObjects);
      ContactManifoldPtr checkIntersection(CollisionShapePtr objectA, CollisionShapePtr objectB);
      std::vector<ContactManifoldPtr> checkIntersectionsAtPoint(const glm::vec3& position, CollisionShapePtr incidentVolume);
      void processCollisions(float duration);
   private:
};