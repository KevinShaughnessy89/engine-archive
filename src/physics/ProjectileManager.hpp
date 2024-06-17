#ifndef _PROJECTILEMANAGER
#define _PROJECTILEMANAGER

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "Projectile.hpp"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"

class ShaderProgram;
class Camera;

class ProjectileManager {
std::unordered_map<int, std::function<void()>> projectileKeyBindings;
    public:
        ProjectileManager();
        std::vector<Projectile> ProjectileRegistry; // holds currently instantiated projectiles
        void popProjectiles(Projectile projectile);
        void fireProjectile(std::string bulletType);
        void integrateGlobal(float duration);
        void drawProjectiles(ShaderProgram* shader);
        void clearResource(std::vector<Projectile>::iterator p);
        void insertCallbackFunction(int key, void(ProjectileManager::*function)());
        void insertCallbackFunctionStr(int key, std::string str, void(ProjectileManager::*function)(std::string));
        void setProjectileKeyBindings(std::string bulletType);
        void pollMouseEvents(); // this should all be seperated from the managers and handled by keyhandling
        void setLastFrameTime(float duration) { lastFrameTime = duration; }

    private:
        std::vector<Projectile> Projectiles; // holds distinct projectile types
        float lastFrameTime = 0;
};

#endif