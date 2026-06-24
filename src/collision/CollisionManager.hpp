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

#include "BroadphaseCandidate.hpp"
#include "collision/ContactResolver.hpp"

enum class CollisionLevel { ONE, TWO, THREE };

class CollisionManager {
   public:
    OctTree* octTree;
    std::vector<CollisionPair> previousFrameCollisions;
    HeightMapGenerator heightMapGenerator;
    FixedRateClock* clock = nullptr;
    CameraUpdateMessage lastCompletedUpdate;
    void setClock(FixedRateClock* clock) { this->clock = clock; }
    TerrainTriangle* lastTerrainTriangle = nullptr;
    CollisionManager() {}
    FixedQueue<HeightGradient> gradientQueue = FixedQueue<HeightGradient>(10);
    ContactResolver contactResolver;
    std::unordered_map<TerrainTriangle*, std::shared_ptr<ContactManifold>> collisions;
    void initOctTree();
    std::vector<std::shared_ptr<ContactManifold>> checkIntersections(
        float deltaTime, std::vector<BroadphaseCandidate> aggregateObjects);
    void updateOctTree();
    void processCollisions(float duration);
    std::vector<TerrainTriangle*> lastTerrainTriangles;
    bool testTrianglesRecursive(const TerrainTriangle* currentTriangle, glm::vec3 cameraPosition,
                                float& terrainHeight, Ray& ray, int maxSteps = 20);
    bool redundantCheck(std::vector<CollisionPair> pair, CollisionObject* obj1,
                        CollisionObject* obj2);
    void smoothTerrainHeight(float& input, bool fallbackCollision);

   private:
};