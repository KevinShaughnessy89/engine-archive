#ifndef _COLLISIONMANAGER
#define _COLLISIONMANAGER

class PhysicsManager;
class ProjectileManager;
class CameraManager;
class EnvironmentManager;
class ContactResolver;
struct ContactPoint;
class PhysicsObject;
class Terrain;
class TerrainTriangle;
class CollisionObject;
class OctTree;
// struct OctTree::Node;
class AABB;
class CollisionResult;

#include <condition_variable>
#include <deque>
#include <queue>
#include <thread>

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
    static constexpr double MIN_UPDATE_INTERVAL = 1.0 / 60.0;  // 16.67ms minimum between updates
    static constexpr double MAX_PROCESSING_TIME = 0.010;       // 10ms max processing time

    bool running = true;
    double currentTime = 0.0;
    double accumulator = 0.0;

    std::chrono::high_resolution_clock::time_point startTime;
    std::chrono::high_resolution_clock::time_point lastFrameTime;
    std::chrono::high_resolution_clock::time_point lastUpdateTime;
    double logicalTime = 0.0;  // Simulated fixed timestep for interpolation

    void initialize() {
        startTime = std::chrono::high_resolution_clock::now();
        lastFrameTime = startTime;
        currentTime = 0.0;
        accumulator = 0.0;
    }
    OctTree* octTree;
    std::vector<CollisionPair> previousFrameCollisions;
    std::thread workerThread;
    std::mutex taskMutex;
    std::condition_variable taskCV;
    std::queue<std::function<void()>> taskQueue;
    const TerrainTriangle* lastTerrainTriangle;
    CollisionManager() { workerThread = std::thread(&CollisionManager::processTaskQueue, this); }
    FixedQueue<HeightGradient> gradientQueue = FixedQueue<HeightGradient>(10);
    void processTaskQueue();
    void initOctTree();
    void updateOctTree();
    void processCollisions(float duration);
    std::vector<CollisionPair> checkIntersections();
    void checkProjectileCollisions();
    void checkCameraTerrainCollisions(float duration, CameraUpdateMessage message);
    bool redundantCheck(std::vector<CollisionPair> pair, CollisionObject* obj1,
                        CollisionObject* obj2);

   private:
    // std::unordered_map<std::pair<std::string,std::string>, ContactManifold,
    // PairHash> contactManifolds;
};

#endif