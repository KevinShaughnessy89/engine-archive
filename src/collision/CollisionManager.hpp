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
class CollisionAABB;
class CollisionResult;

enum class CollisionLevel{ 
    ONE, 
    TWO, 
    THREE
};

struct CollisionPair {

    public:
        CollisionResult* result;
        CollisionObject* obj1;
        CollisionObject* obj2;
        CollisionLevel level;
        int collisionDuration;
        CollisionPair(CollisionResult* r, CollisionObject* o1, CollisionObject* o2, CollisionLevel l, int duration)
                : result(r), obj1(o1), obj2(o2), level(l), collisionDuration(duration) {}
        CollisionPair() : result(nullptr), obj1(nullptr), obj2(nullptr), level(CollisionLevel::TWO), collisionDuration(0) {}
        ~CollisionPair() {
            delete result; 
            obj1 = obj2 = nullptr;
            result = nullptr;
        }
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