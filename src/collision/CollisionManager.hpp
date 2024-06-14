#ifndef _COLLISIONMANAGER
#define _COLLISIONMANAGER

class PhysicsManager;
class ProjectileManager;
class Camera;

class CollisionManager {

    public:
        CollisionManager(PhysicsManager* phys, ProjectileManager* proj);
        void ProcessCollisions(Camera& _CameraManager, float duration);
        void checkProjectileCollisions();
        void checkObjectCollisions(float duration);
        void checkCameraCollisions(Camera& _CameraManager);
    private:
        Camera* _CameraManager;
        PhysicsManager* _PhysicsManager;
        ProjectileManager* _ProjectileManager;
};

#endif