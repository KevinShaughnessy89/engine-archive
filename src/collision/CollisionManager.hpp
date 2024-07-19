#ifndef _COLLISIONMANAGER
#define _COLLISIONMANAGER

class PhysicsManager;
class ProjectileManager;
class Camera;
class EnvironmentManager;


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
        std::unordered_map<std::pair<std::string,std::string>, ContactManifold> contactManifolds;
        Camera& m_CameraManager;
        PhysicsManager& m_PhysicsManager;
        ProjectileManager& m_ProjectileManager;
        EnvironmentManager& m_EnvironmentManager;
};

#endif