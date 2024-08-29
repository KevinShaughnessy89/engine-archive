#ifndef _GAME
#define _GAME

#include "Config.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Display.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ResourceManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/LightManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/environment/EnvironmentManager.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include "/home/kevinshaughnessy89/engine/src/MouseHandling.h"
#include "/home/kevinshaughnessy89/engine/src/InputHandler.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"

#define glCheckError() glCheckError_(__FILE__, __LINE__)

class Game {

    private:
        EnvironmentManager m_EnvironmentManager;
        Display m_DisplayManager;
        ResourceManager m_ResourceManager;
        PhysicsManager m_PhysicsManager;
        LightManager m_LightManager;
        Camera m_CameraManager;
        ProjectileManager m_ProjectileManager;
        CollisionManager m_CollisionManager;
        KeyHandling m_KeyHandler;
        MouseHandling m_MouseHandler;
        InputHandler m_InputHandler;
        ContactResolver m_ContactResolver;
        GLFWwindow* window;

    public:
        Game() :
            m_ContactResolver(),
            m_PhysicsManager(), 
            m_LightManager(), 
            m_CameraManager(),
            m_ProjectileManager(m_CameraManager), 
            m_DisplayManager(m_LightManager, m_PhysicsManager, m_ProjectileManager, m_EnvironmentManager, m_CameraManager),
            m_CollisionManager(m_PhysicsManager, m_ProjectileManager, m_CameraManager, m_EnvironmentManager, m_ContactResolver), 
            m_KeyHandler(), 
            m_MouseHandler(),
            m_ResourceManager(Config::ObjectPath, Config::ProjectilePath, Config::LightPath, 
                                Config::CameraPath, Config::EnvironmentPath),
            m_InputHandler(m_KeyHandler, m_MouseHandler),
            m_EnvironmentManager(m_CameraManager, m_CollisionManager) {}
        bool initGL(int argc, char **argv);
        void run();
        void update(float duration);
        GLenum glCheckError_(const char *file, int line);


};

#endif