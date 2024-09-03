#ifndef _COLLISIONMANAGER
#define _COLLISIONMANAGER

#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"

class PhysicsManager;
class ProjectileManager;
class CameraManager;
class EnvironmentManager;
class ContactResolver;
struct ContactPoint;
class PhysicsObject;
class Terrain;


class CollisionManager {

    public:
        OctTree* octTree;
        CollisionManager() {}
        void initOctTree();
        void ProcessCollisions(float duration);
        void checkProjectileCollisions();
        void checkDynamicObjectCollisions(float duration);
        void checkDynamicStaticObjectCollisions(float duration);
        void checkCameraCollisions();
        void checkObjectTerrainCollisions();
        void checkCameraTerrainCollisions();
    private:
        std::unordered_map<std::pair<std::string,std::string>, ContactManifold, PairHash> contactManifolds;
};

#endif