#include "core/PrecompiledHeader.hpp"
#include "Game.hpp"

#include "Config.hpp"
#include "Core.hpp"
#include "FrameCounter.hpp"
#include "audio/AudioManager.hpp"
#include "collision/CollisionManager.hpp"
#include "collision/ContactResolver.hpp"
#include "core/InputHandler.hpp"
#include "core/KeyHandling.hpp"
#include "core/ModuleManager.hpp"
#include "core/MouseHandling.hpp"
#include "core/SystemUtilities.hpp"
#include "environment/ChunkManager.hpp"
#include "environment/EnvironmentManager.hpp"
#include "gui/ImGuiFrameScope.hpp"
#include "gui/MainMenu.hpp"
#include "imgui.h"
#include "physics/PhysicsManager.hpp"
#include "physics/ProjectileManager.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/LightManager.hpp"
#include "rendering/ResourceManager.hpp"
#include "rendering/TextureManager.hpp"

GameState Game::state = GameState::MAIN_MENU;

Game::Game() {
    systemCore = new Core();
}

void Game::onKeyEvent(int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ENTER && action == GLFW_PRESS && (mods & GLFW_MOD_ALT)) {
        toggleFullscreen(window);
    }
}

void Game::onContinuousInput(double deltaTime, const KeyHandling& keyHandler) {
}

void Game::focus_callback(GLFWwindow* window, int focused) {
    if (focused) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        int width, height;
        glfwGetWindowSize(window, &width, &height);
        glfwSetCursorPos(window, width * 0.5f, height * 0.5f);
    } else {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
}

bool Game::init() {
    Game::state = GameState::MAIN_MENU;

    std::cout << "Initializing GLFW...\n";
    if (!glfwInit()) {
        std::cout << "Error initializing GLFW...\n";
    }

    std::cout << "Setting GLFW window hints...\n";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);  // request a 24-bit depth buffer

    std::cout << "Creating GLFW window...\n";
    this->window =
        glfwCreateWindow(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT, "Engine", NULL, NULL);

    if (window == NULL) {
        std::cout << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    std::cout << "Window created successfully.\n";

    std::cout << "Making context current...\n";
    glfwMakeContextCurrent(window);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    std::cout << "Initializing GLEW...\n";
    glewExperimental = GL_TRUE;
    GLenum glewError = glewInit();
    if (glewError != GLEW_OK) {
        printf("Error initializing GLEW! %s\n", glewGetErrorString(glewError));
        return false;
    }

    /* if (glfwRawMouseMotionSupported()) {
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }
    */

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

    std::cout << glGetString(GL_VERSION) << std::endl;

    int framebufferWidth, framebufferHeight;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0, 1.0);
    // Initialize core system
    std::cout << glCheckError() << std::endl;
    // MODULES
    Modules.registerModule(&Textures, "TextureManager");
    // AUDIO
    Audio.init();
    // DISPLAY
    Display.loadShaders();
    Display.setAspectValues(framebufferWidth, framebufferHeight);

    // Register clock callbacks
    clock120 = new FixedRateClock(120);
    clock240 = new FixedRateClock(240);

    Camera.setClock(clock120);

    clock240->registerCallback([](float deltaTime) {
        float dt = static_cast<float>(deltaTime) / 1e9;
        Physics.runPhysics(dt);
        Collision.processCollisions(dt);
    });

    clock120->registerCallback([](float deltaTime) { Camera.processUpdateQueue(deltaTime); });

    // EVENT HANDLING
    Input.addKeyObserver(&Camera);
    Input.addKeyObserver(&Projectiles);
    Input.addMouseObserver(&Projectiles);
    Input.addMouseObserver(&Camera);
    CollisionEventHandler.subscribe(EventType::COLLISION_EVENT, Camera.processCompletedCollision);
    WorldObjects.addProvider(&Chunks);
    WorldObjects.addProvider(&Physics);

    // ASSET MANAGEMENT

    Resource.createBatches();  // Should set these up so they initalize in the proper
    Resource.buildObjects();   // sequence automatically
    Resource.buildProjectiles();
    Resource.buildLightSources();
    Resource.setCameraValues();
    Resource.buildEnemies();

    Modules.startInitialization();

    // Collision.initOctTree();
    //  m_ResourceManager.buildEnvironmentRegistry(m_EnvironmentManager);
    Light.initUBOs();
    Camera.init();
    // Camera.setTerrain(Core::Environment.getTerrain(Camera.getCameraPosition()));
    // Collision.setTerrain(Core::Environment.getTerrain(Camera.getCameraPosition()));
    // WINDOW AND CALLBACKS
    mainMenu.init(window);

    glfwSetWindowUserPointer(window, &Input);
    glfwSetKeyCallback(window, Input.keyboard_callback_);
    glfwSetCursorPosCallback(window, Input.mouseCursor_callback_);
    glfwSetMouseButtonCallback(window, Input.mouseButton_callback_);
    glfwSetWindowFocusCallback(window, focus_callback);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    Mouse.printObservers();

    std::shared_future<void> textureFuture = Modules.getReadyFuture("TextureManager");
    textureFuture.wait();

    // Main context GL calls
    Textures.loadTextures();  // Environment.init() depends on textures being done
    Environment.init();
    Projectiles.init();

    Display.setRendererWindowHeight(framebufferHeight);
    Display.setRendererWindowWidth(framebufferWidth);
    Display.init();
    return true;
}

void Game::runMainMenu() {
    glClear(GL_COLOR_BUFFER_BIT);
    ImGuiFrameScope imguiFrame;

    switch (state) {
        case GameState::MAIN_MENU:
            state = updateMenu();
            break;

        case GameState::LOADING:
            state = updateLoading();
        case GameState::RUNNING:
            glClear(GL_COLOR_BUFFER_BIT);
    }
}

GameState Game::updateLoading() {
    Chunks.startIfNeeded();
    Chunks.update();
    return mainMenu.renderLoadingScreen(Chunks.getLoadingProgress());
}

GameState Game::updateMenu() {
    return mainMenu.renderMainMenu();
}

void Game::updateWorld(double deltaTime, double currentTime) {
    Input.processContinuousKeyboardInput(deltaTime);
    Camera.Update(deltaTime);
    Chunks.update();
    Environment.update(deltaTime);
    Global::frameCounter++;
}

double renderTime = glfwGetTime();
double lastRenderTime = glfwGetTime();

void Game::update(double deltaTime, double currentTime) {
    switch (state) {
        case GameState::ENTRY:
            mainMenu.runEntrySplash();
            state = GameState::INIT;
            break;
        case GameState::INIT:
            init();
            state = GameState::MAIN_MENU;
            break;
        case GameState::MAIN_MENU:
        case GameState::LOADING:
            runMainMenu();
            break;
        case GameState::RUNNING: {
            if (!clocksStarted) {
                clock120->start();
                clock240->start();
                clocksStarted = true;
            }
            updateWorld(deltaTime, currentTime);
            Display.render(currentTime);
            double now = glfwGetTime();
            renderTime = now - lastRenderTime;
            lastRenderTime = now;
            break;
        }
        case GameState::QUIT:
            glfwTerminate();
            break;
    }
}

double lastSwapTime = glfwGetTime();
double swapTime = glfwGetTime();

double lastUpdateTime = glfwGetTime();
double updateTime = glfwGetTime();

void Game::run() {
    float lastFrameTime = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        double deltaTime = currentTime - lastFrameTime;
        lastFrameTime = currentTime;
        update(deltaTime, currentTime);
        double now = glfwGetTime();
        double dtUpdate = now - lastUpdateTime;
        lastUpdateTime = now;
        glfwPollEvents();
        glfwSwapBuffers(window);
        now = glfwGetTime();
        double swapTime = now - lastSwapTime;
        lastSwapTime = now;
        


      //  printf("update time: %f ms\n", dtUpdate * 1000.0);
      //  printf("render time: %f ms\n", renderTime * 1000.0);
      //  printf("swap time: %f ms\n", swapTime * 1000.0);

    }

    glfwTerminate();
}

GLenum Game::glCheckError_(const char* file, int line) {
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        std::string error;
        switch (errorCode) {
            case GL_INVALID_ENUM:
                error = "INVALID_ENUM";
                break;
            case GL_INVALID_VALUE:
                error = "INVALID_VALUE";
                break;
            case GL_INVALID_OPERATION:
                error = "INVALID_OPERATION";
                break;
            case GL_STACK_OVERFLOW:
                error = "STACK_OVERFLOW";
                break;
            case GL_STACK_UNDERFLOW:
                error = "STACK_UNDERFLOW";
                break;
            case GL_OUT_OF_MEMORY:
                error = "OUT_OF_MEMORY";
                break;
            case GL_INVALID_FRAMEBUFFER_OPERATION:
                error = "INVALID_FRAMEBUFFER_OPERATION";
                break;
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}
