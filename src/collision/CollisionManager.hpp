#include "core/PrecompiledHeader.hpp"
#ifndef _COLLISIONMANAGER
#define _COLLISIONMANAGER

class PhysicsManager;
class ProjectileManager;
class CameraManager;
class EnvironmentManager;
struct ContactPoint;
class PhysicsObject;
class Terrain;
class TerrainTriangle;
class CollisionObject;
class OctTree;
// struct OctTree::Node;
class AABB;
class FixedRateClock;
struct CollisionResult;
class ContactManifold;
class Ray;

#include <atomic>
#include <condition_variable>
#include <deque>
#include <queue>
#include <thread>

#include "collision/ContactResolver.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "rendering/CameraUpdateMessage.hpp"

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
        float deltaTime, std::vector<std::shared_ptr<PhysicsObject>> aggregateObjects);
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

#endif
