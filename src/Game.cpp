#include "Game.h"
#include "Config.h"
#include "Core.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/DisplayManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/CameraManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ResourceManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/LightManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/environment/EnvironmentManager.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include "/home/kevinshaughnessy89/engine/src/MouseHandling.h"
#include "/home/kevinshaughnessy89/engine/src/InputHandler.h"
#include "/home/kevinshaughnessy89/engine/src/audio/AudioManager.h"

Game::Game() {
    systemCore = new Core();
}

bool Game::initGL(int argc, char **argv) {
    if (!glfwInit()) {
        std:: cout <<"Error initializing glfw...\n";
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    this->window = glfwCreateWindow(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT, "engine", NULL, NULL);

    if (window == NULL) {
        std:: cout << "Failed to create GLFW window" << std:: endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    GLenum glewError        = glewInit();
    if (glewError != GLEW_OK) {
        printf("Error initializing GLEW! %s\n", glewGetErrorString(glewError));
    return false;
    } 

    stbi_set_flip_vertically_on_load(true);

    // Set the viewport
    glViewport(0.f, 0.f, Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);
    // Initialize clear color
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glEnable(GL_BLEND);
    glEnable(GL_PRIMITIVE_RESTART);
    glPrimitiveRestartIndex(0xFFFF);  // Often uses the max value of your index type
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_DEBUG_OUTPUT);
    std::cout << glGetString(GL_VERSION) << std:: endl;
    // Initialize core system
    systemCore->init();
    std::cout << glCheckError() << std::endl;
    // AUDIO
    Audio.init();
    // DISPLAY
    Display.loadShaders();
    // EVENT HANDLING
    Keyboard.addObserver(&Camera);
    Mouse.addObserver(&Projectiles);
    Mouse.addObserver(&Camera);
    // ASSET MANAGEMENT
    Resource.buildObjects();
    Resource.buildProjectiles();
    Resource.buildLightSources();
    Resource.setCameraValues();
    Environment.init();
    Texture.init();
    // m_ResourceManager.buildEnvironmentRegistry(m_EnvironmentManager);
    Light.initUBOs();
    // Camera.setTerrain(Core::Environment.getTerrain(Camera.getCameraPosition()));
    // Collision.setTerrain(Core::Environment.getTerrain(Camera.getCameraPosition()));
    Display.updateProjectionMatrix();
    // WINDOW AND CALLBACKS
    
    glfwSetWindowUserPointer(window, &Input);
    glfwSetKeyCallback(window, Input.keyboard_callback_);
    glfwSetCursorPosCallback(window, Input.mouseCursor_callback_);
    glfwSetMouseButtonCallback(window, Input.mouseButton_callback_);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    return true;
}

void Game::update(float deltaTime) {

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    Core::Audio().update();
    Collision.ProcessCollisions(deltaTime); // maybe run before integration
    Physics.runPhysics(deltaTime); 
    Projectiles.integrateGlobal(deltaTime);
    Keyboard.processContinousInput(deltaTime);
    Projectiles.setLastFrameTime(deltaTime);
    Core::Contact().updateAverageTime(deltaTime);
    Environment.update(deltaTime);
    Camera.Update(deltaTime);
}

using Clock = std::chrono::high_resolution_clock;
void Game::run() {
    float lastFrameTime = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        float currentTime = glfwGetTime();
        float deltaTime = currentTime - lastFrameTime;
        lastFrameTime = currentTime;
        update(deltaTime);
        Display.render();
        //glCheckError();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
}

GLenum Game::glCheckError_(const char *file, int line) {
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR)
    {
        std:: string error;
        switch (errorCode)
        {
            case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
            case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
            case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
            case GL_STACK_OVERFLOW:                error = "STACK_OVERFLOW"; break;
            case GL_STACK_UNDERFLOW:               error = "STACK_UNDERFLOW"; break;
            case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
        }
        std:: cout << error << " | " << file << " (" << line << ")" << std:: endl;
    }
    return errorCode;
}