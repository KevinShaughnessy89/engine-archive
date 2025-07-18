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
class CollisionObject;
class OctTree;
// struct OctTree::Node;
class AABB;
class CollisionResult;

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
        CollisionManager() {}
        void initOctTree();
        void updateOctTree();
        void ProcessCollisions(float duration);
        std::vector<CollisionPair> checkIntersections();
        void checkProjectileCollisions();
        void checkCameraTerrainCollisions();
        bool redundantCheck(std::vector<CollisionPair> pair, CollisionObject* obj1, CollisionObject* obj2);
    private:
        // std::unordered_map<std::pair<std::string,std::string>, ContactManifold, PairHash> contactManifolds;
};

#endif