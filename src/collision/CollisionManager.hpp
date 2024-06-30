#ifndef _COLLISIONMANAGER
#define _COLLISIONMANAGER

#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"

class CollisionManager {

    public:
        CollisionManager(PhysicsManager* phys, ProjectileManager* proj, Camera* camera);
        void ProcessCollisions(float duration);
        void checkProjectileCollisions();
        void checkObjectCollisions(float duration);
        void checkCameraCollisions();
    private:
        Camera* _CameraManager;
        PhysicsManager* _PhysicsManager;
        ProjectileManager* _ProjectileManager;
};

#endif