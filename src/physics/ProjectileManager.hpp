#ifndef _PROJECTILEMANAGER
#define _PROJECTILEMANAGER

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/Observer.h"

#include "Projectile.hpp"
class Ray;
class ShaderProgram;
class Camera;

class ProjectileManager : public Observer {
    
std::unordered_map<int, std::function<void()>> projectileKeyBindings;
    public:
        ProjectileManager(Camera* _CameraManager);
        std::vector<Projectile> ProjectileRegistry; // holds currently instantiated projectiles
        void addProjectile(Projectile projectile);
        void fireProjectile(std::string bulletType);
        void integrateGlobal(float duration);
        void drawProjectiles(ShaderProgram* shader);
        void clearResource(std::vector<Projectile>::iterator p);
        void insertCallbackFunction(int key, void(ProjectileManager::*function)());
        void insertCallbackFunctionStr(int key, std::string str, void(ProjectileManager::*function)(std::string));
        void setProjectileKeyBindings(std::string bulletType);
        void mouseButtonEvent(int button, int action, int mods) override; 
        void setLastFrameTime(float duration) { lastFrameTime = duration; }

    private:
        Camera* _CameraManager;
        std::vector<Projectile> Projectiles; // holds distinct projectile types
        float lastFrameTime = 0;
};

#endif