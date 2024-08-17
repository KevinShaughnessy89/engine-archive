#ifndef _PROJECTILEMANAGER
#define _PROJECTILEMANAGER

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/MouseObserver.h"
#include "Projectile.hpp"

class Projectile;
class Ray;
class ShaderProgram;
class Camera;

class ProjectileManager : public MouseObserver {
    
std::unordered_map<int, std::function<void()>> projectileKeyBindings;
    public:
        ProjectileManager(Camera& extCameraManager) : m_CameraManager(extCameraManager) { setProjectileKeyBindings("bullet1"); }
        std::vector<Projectile*> projectileRegistry;
        void addProjectile(Projectile projectile);
        void fireProjectile(std::string bulletType);
        void integrateGlobal(float duration);
        void checkLifetimes();
        void drawProjectiles(ShaderProgram* shader);
        std::vector<Projectile*>::iterator clearResource(std::vector<Projectile*>::iterator p);
        void insertCallbackFunction(int key, void(ProjectileManager::*function)());
        void insertCallbackFunctionStr(int key, std::string str, void(ProjectileManager::*function)(std::string));
        void setProjectileKeyBindings(std::string bulletType);
        void mouseButtonEvent(int button, int action, int mods) override; 
        void setLastFrameTime(float duration) { lastFrameTime = duration; }

    private:
        Camera& m_CameraManager;
        std::vector<Projectile> projectiles; // holds distinct projectile types
        float lastFrameTime = 0;
};

#endif