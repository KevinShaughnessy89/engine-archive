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

#include "BroadphaseCandidatePair.hpp"
#include "collision/ContactResolver.hpp"
#include "CollisionAliases.hpp"

class CollisionManager {
   public:
      CollisionManager() {}
      ContactResolver contactResolver;
      std::vector<ContactManifoldPtr> checkDynamicIntersections(std::vector<CollisionObjectPtr> aggregateObjects);
      std::vector<ContactManifoldPtr> checkStaticGeometryIntersections(std::vector<CollisionGeometryCandidatePair> aggregateObjects);
      ContactManifoldPtr checkIntersection(CollisionShapePtr objectAPtr, CollisionShapePtr objectBPtr);
      std::vector<ContactManifoldPtr> checkIntersectionsAtPoint(const glm::vec3& position, CollisionShapePtr incidentVolume);
      void processCollisions(float duration);
   private:
};