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

struct CollisionPair {
    CollisionResult* result;
    CollisionObject* obj1;
    CollisionObject* obj2;
    CollisionLevel level;
    int collisionDuration;

    // Constructors
    CollisionPair(CollisionResult* r, CollisionObject* o1, CollisionObject* o2, CollisionLevel l,
                  int duration);
    CollisionPair();

    // Declare the Rule of 5 functions
    CollisionPair(const CollisionPair& other);                 // Copy constructor
    CollisionPair& operator=(const CollisionPair& other);      // Copy assignment
    CollisionPair(CollisionPair&& other) noexcept;             // Move constructor
    CollisionPair& operator=(CollisionPair&& other) noexcept;  // Move assignment
    ~CollisionPair();                                          // Destructor
};

template <typename T>
class FixedQueue {
    std::deque<T> data;
    size_t maxSize;

   public:
    FixedQueue(size_t maxSize_) : maxSize(maxSize_) {}

    void push(const T& value) {
        if (data.size() == maxSize) {
            data.pop_front();  // Remove oldest
        }
        data.push_back(value);  // Add newest
    }

    // Accessors
    const T& front() const { return data.front(); }
    const T& back() const { return data.back(); }
    size_t size() const { return data.size(); }
    bool empty() const { return data.empty(); }
    T& operator[](size_t index) { return data[index]; }
    const T& operator[](size_t index) const { return data[index]; }
};

struct HeightGradient {
    HeightGradient(float height, float time) : height(height), time(time) {}
    float height;
    float time;
};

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
    std::unordered_map<TerrainTriangle*, ContactManifold*> collisions;
    void initOctTree();
    std::vector<ContactManifold*> checkDynamicTerrainIntersections(
        float deltaTime, std::vector<std::shared_ptr<PhysicsObject>> aggregateObjects);
    void updateOctTree();
    void processCollisions(float duration);
    std::vector<TerrainTriangle*> lastTerrainTriangles;
    std::vector<CollisionPair> checkIntersections();
    void checkProjectileCollisions();
    bool testTrianglesRecursive(const TerrainTriangle* currentTriangle, glm::vec3 cameraPosition,
                                float& terrainHeight, Ray& ray, int maxSteps = 20);
    void checkCameraTerrainCollisions(float duration, CameraUpdateMessage message);
    bool redundantCheck(std::vector<CollisionPair> pair, CollisionObject* obj1,
                        CollisionObject* obj2);
    void smoothTerrainHeight(float& input, bool fallbackCollision);
    std::vector<ContactManifold*> checkDynamicDynamicIntersections(
        float deltaTime, std::vector<std::shared_ptr<PhysicsObject>> aggregateObjects);

   private:
};

#endif
