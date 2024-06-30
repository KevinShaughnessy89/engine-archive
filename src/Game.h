#ifndef _GAME
#define _GAME

#include "Config.h"
#include "Display.h"
#include "Camera.h"
#include "ResourceManager.h"
#include "LightManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include "/home/kevinshaughnessy89/engine/src/MouseHandling.h"

class Game {

    private:
        Display DisplayManager;
        ResourceManager ResourceManager(CONFIG::ObjectPath, CONFIG::ProjectilePath, CONFIG::LightPath, CONFIG::CameraPath);
        PhysicsManager PhysicsManager;
        LightManager LightManager;
        Camera CameraManager;
        ProjectileManager ProjectileManager(CameraManager);
        CollisionManager CollisionManager(PhysicsManager, ProjectileManager, CameraManager);
        KeyHandling KeyHandler;
        MouseHandling MouseHandler;
        GLFWwindow* window;

    public:
        void init();
        void run();
        void update();
        void render();

};

#endif