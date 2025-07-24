#include "Game.hpp"
#include "Config.hpp"
#include "Core.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/ResourceManager.hpp"
#include "rendering/LightManager.hpp"
#include "rendering/TextureManager.hpp"
#include "physics/ProjectileManager.hpp"
#include "physics/PhysicsManager.hpp"
#include "collision/CollisionManager.hpp"
#include "collision/ContactResolver.hpp"
#include "environment/EnvironmentManager.hpp"
#include "core/KeyHandling.hpp"
#include "core/MouseHandling.hpp"
#include "core/InputHandler.hpp"
#include "audio/AudioManager.hpp"
#include "environment/ChunkManager.hpp"
#include "core/SystemUtilities.hpp"


Game::Game() {
    systemCore = new Core();
}

void Game::onKeyEvent(int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ENTER && action == GLFW_PRESS && (mods & GLFW_MOD_ALT)) {
        toggleFullscreen(window);
    }
}

void Game::onContinuousInput(float deltaTime, const KeyHandling& keyHandler) {

}

bool Game::init(int argc, char **argv) {
    std::cout << "Initializing GLFW...\n";
    if (!glfwInit()) {
        std::cout << "Error initializing GLFW...\n";
    }

    std::cout << "Setting GLFW window hints...\n";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24); // request a 24-bit depth buffer

    std::cout << "Creating GLFW window...\n";
    this->window = glfwCreateWindow(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT, "engine", NULL, NULL);

    if (window == NULL) {
        std::cout << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    std::cout << "Window created successfully.\n";

    std::cout << "Making context current...\n";
    glfwMakeContextCurrent(window);

    std::cout << "Initializing GLEW...\n";
    glewExperimental = GL_TRUE;
    GLenum glewError = glewInit();
    if (glewError != GLEW_OK) {
        printf("Error initializing GLEW! %s\n", glewGetErrorString(glewError));
        return false;
    }
    std::cout << "GLEW initialized.\n";

    std::cout << "Setting stb_image flip...\n";
    stbi_set_flip_vertically_on_load(true);

    std::cout << "Setting OpenGL viewport and state...\n";
    glViewport(0.f, 0.f, Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glEnable(GL_BLEND);
    glEnable(GL_PRIMITIVE_RESTART);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearDepth(1.0);
    glPrimitiveRestartIndex(0xFFFF);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEBUG_OUTPUT);
    std::cout << "OpenGL state initialized.\n";

    std::cout << glGetString(GL_VERSION) << std:: endl;
    
    int framebufferWidth, framebufferHeight;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    
    // Initialize core system
    std::cout << glCheckError() << std::endl;
    // AUDIO
    Audio.init();
    // DISPLAY
    Display.loadShaders();
    Display.setAspectValues(framebufferWidth, framebufferHeight);
    Display.init();
    // EVENT HANDLING
    Input.addKeyObserver(&Camera);
    Input.addMouseObserver(&Projectiles);
    Input.addMouseObserver(&Camera);
    // ASSET MANAGEMENT
    Textures.addDirectory(AssetFilePath::terrainTextures);
    Textures.addDirectory(AssetFilePath::skyboxTextures);
    Textures.addDirectory(AssetFilePath::objectTextures);
    Textures.addDirectory(AssetFilePath::particleTextures); 
    Textures.loadTextureDataFromDirectories();
    Resource.createBatches(); // Should set these up so they initalize in the proper
    Resource.buildObjects();  // sequence automatically
    Resource.buildProjectiles();
    Resource.buildLightSources();
    Resource.setCameraValues();
    Environment.init();
    Textures.init();
    //Collision.initOctTree();
    // m_ResourceManager.buildEnvironmentRegistry(m_EnvironmentManager);
    Light.initUBOs();
    Camera.init();
    // Camera.setTerrain(Core::Environment.getTerrain(Camera.getCameraPosition()));
    // Collision.setTerrain(Core::Environment.getTerrain(Camera.getCameraPosition()));
    // WINDOW AND CALLBACKS
    Chunks.init();

    
    glfwSetWindowUserPointer(window, &Input);
    glfwSetKeyCallback(window, Input.keyboard_callback_);
    glfwSetCursorPosCallback(window, Input.mouseCursor_callback_);
    glfwSetMouseButtonCallback(window, Input.mouseButton_callback_);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    Mouse.printObservers();
    return true;
}

void Game::update(float deltaTime) {

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // Core::Audio().update();
    //Collision.ProcessCollisions(deltaTime); // maybe run before integration
    //Physics.runPhysics(deltaTime); 
    //Projectiles.integrateGlobal(deltaTime);
    Input.processContinuousKeyboardInput(deltaTime);
    //Projectiles.setLastFrameTime(deltaTime);
    //Core::Contact().updateAverageTime(deltaTime);
    Environment.update(deltaTime);
    Chunks.update();
    Camera.Update(deltaTime);
}

void Game::run() {
    float lastFrameTime = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        float currentTime = glfwGetTime();
        float deltaTime = currentTime - lastFrameTime;
        lastFrameTime = currentTime;
        update(deltaTime);
        Display.render();
        glfwPollEvents();
        glfwSwapBuffers(window);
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