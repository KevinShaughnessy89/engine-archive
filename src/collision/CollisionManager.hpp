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

#include <thread>
#include <queue>
#include <condition_variable>

enum class CollisionLevel{ 
    ONE, 
    TWO, 
    THREE
};

struct CollisionPair {
    CollisionResult* result;
    CollisionObject* obj1;
    CollisionObject* obj2;
    CollisionLevel level;
    int collisionDuration;

    // Constructors
    CollisionPair(CollisionResult* r, CollisionObject* o1, CollisionObject* o2, CollisionLevel l, int duration);
    CollisionPair();
    
    // Declare the Rule of 5 functions
    CollisionPair(const CollisionPair& other);                  // Copy constructor
    CollisionPair& operator=(const CollisionPair& other);       // Copy assignment
    CollisionPair(CollisionPair&& other) noexcept;             // Move constructor
    CollisionPair& operator=(CollisionPair&& other) noexcept;   // Move assignment
    ~CollisionPair();                                           // Destructor
};



class CollisionManager {

    public:
        OctTree* octTree;
        std::vector<CollisionPair> previousFrameCollisions;
        std::thread workerThread;
        std::mutex taskMutex;
        std::condition_variable taskCV;
        std::queue<std::function<void()>> taskQueue;
        const TerrainTriangle* lastTerrainTriangle;
        CollisionManager() {
            workerThread = std::thread(&CollisionManager::processTaskQueue, this);
        }
        void processTaskQueue();
        void initOctTree();
        void updateOctTree();
        void processCollisions(float duration);
        std::vector<CollisionPair> checkIntersections();
        void checkProjectileCollisions();
        void checkCameraTerrainCollisions();
        bool redundantCheck(std::vector<CollisionPair> pair, CollisionObject* obj1, CollisionObject* obj2);
    private:
        float footRadius = 0.3f;
        std::vector<glm::vec3> rayOffsets = {
        glm::vec3( 0.0f, 0.0f,  0.0f),        // center
        glm::vec3( footRadius, 0.0f,  0.0f),  // right
        glm::vec3(-footRadius, 0.0f,  0.0f),  // left
        glm::vec3( 0.0f, 0.0f,  footRadius),  // forward
        glm::vec3( 0.0f, 0.0f, -footRadius),  // backward
    };

        // std::unordered_map<std::pair<std::string,std::string>, ContactManifold, PairHash> contactManifolds;
};

#endif