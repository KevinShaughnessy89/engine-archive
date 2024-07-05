#ifndef _COLLISIONMANAGER
#define _COLLISIONMANAGER

class PhysicsManager;
class ProjectileManager;
class Camera;


class CollisionManager {

    public:
        CollisionManager(PhysicsManager& extPhysicsManager, ProjectileManager& extProjectileManager, Camera& extCameraManager) :
        m_PhysicsManager(extPhysicsManager), m_CameraManager(extCameraManager), m_ProjectileManager(extProjectileManager) {}
        void ProcessCollisions(float duration);
        void checkProjectileCollisions();
        void checkObjectCollisions(float duration);
        void checkCameraCollisions();
    private:
        Camera& m_CameraManager;
        PhysicsManager& m_PhysicsManager;
        ProjectileManager& m_ProjectileManager;
};

#endif