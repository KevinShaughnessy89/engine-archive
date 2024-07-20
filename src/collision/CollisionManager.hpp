#ifndef _COLLISIONMANAGER
#define _COLLISIONMANAGER

class PhysicsManager;
class ProjectileManager;
class Camera;
class EnvironmentManager;
#include "/home/kevinshaughnessy89/engine/src/collision/ObjectContact.h"

struct PairHash {
    template<class T1, class T2>
    std::size_t operator() (const std::pair<T1,T2>& pair) const {
        auto h1 = std::hash<T1>{}(pair.first);
        auto h2 = std::hash<T2>{}(pair.second);
        return h1 ^ (h2 << 1);
    }
};

class CollisionManager {

    public:
        CollisionManager(PhysicsManager& extPhysicsManager, ProjectileManager& extProjectileManager, Camera& extCameraManager,
                        EnvironmentManager& extEnvironmentManager) :
        m_PhysicsManager(extPhysicsManager), 
        m_CameraManager(extCameraManager), 
        m_ProjectileManager(extProjectileManager),
        m_EnvironmentManager(extEnvironmentManager) {}
        void ProcessCollisions(float duration);
        void checkProjectileCollisions();
        void checkDynamicObjectCollisions(float duration);
        void checkDynamicStaticObjectCollisions(float duration);
        void checkCameraCollisions();
    private:
        std::unordered_map<std::pair<std::string,std::string>, ContactManifold, PairHash> contactManifolds;
        Camera& m_CameraManager;
        PhysicsManager& m_PhysicsManager;
        ProjectileManager& m_ProjectileManager;
        EnvironmentManager& m_EnvironmentManager;
};

#endif