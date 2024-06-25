#ifndef _COLLISIONMANAGER
#define _COLLISIONMANAGER

#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"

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