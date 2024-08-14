#include "Game.h"
#include "Config.h"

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
    std:: cout << glGetString(GL_VERSION) << std:: endl;
    // DISPLAY
    m_DisplayManager.loadModelShader(
        "/home/kevinshaughnessy89/engine/src/rendering/shaders/modelShader.vx", 
        "/home/kevinshaughnessy89/engine/src/rendering/shaders/modelShader.fg"
    );
    m_DisplayManager.loadLightShader(
        "/home/kevinshaughnessy89/engine/src/rendering/shaders/lightShader.vx", 
        "/home/kevinshaughnessy89/engine/src/rendering/shaders/lightShader.fg"
    );
    m_DisplayManager.loadTerrainShader(
    "/home/kevinshaughnessy89/engine/src/rendering/shaders/terrainShader.vx", 
    "/home/kevinshaughnessy89/engine/src/rendering/shaders/terrainShader.fg"
    );
    m_DisplayManager.LoadSkyShader(
    "/home/kevinshaughnessy89/engine/src/rendering/shaders/skybox.vx", 
    "/home/kevinshaughnessy89/engine/src/rendering/shaders/skybox.fg"
    );
    // EVENT HANDLING
    m_KeyHandler.addObserver(&m_CameraManager);
    m_MouseHandler.addObserver(&m_ProjectileManager);
    m_MouseHandler.addObserver(&m_CameraManager);
    // ASSET MANAGEMENT
    m_ResourceManager.buildObjects(m_PhysicsManager);
    m_ResourceManager.buildProjectiles(m_ProjectileManager);
    m_ResourceManager.buildLightSources(m_LightManager);
    m_EnvironmentManager.init(m_DisplayManager.getSkyShader(), m_DisplayManager.getTerrainShader());
    m_ResourceManager.setCameraValues(m_CameraManager);
    // m_ResourceManager.buildEnvironmentRegistry(m_EnvironmentManager);
    m_LightManager.initUBOs();
    m_CameraManager.setTerrain(m_EnvironmentManager.getTerrain());
    m_CollisionManager.setTerrain(m_EnvironmentManager.getTerrain());
    m_DisplayManager.updateProjectionMatrix();
    // WINDOW AND CALLBACKS
    
    glfwSetWindowUserPointer(window, &m_InputHandler);
    glfwSetKeyCallback(window, InputHandler::keyboard_callback_);
    glfwSetCursorPosCallback(window, InputHandler::mouseCursor_callback_);
    glfwSetMouseButtonCallback(window, InputHandler::mouseButton_callback_);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    return true;
}

void Game::update(float deltaTime) {

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    m_CollisionManager.ProcessCollisions(deltaTime); // maybe run before integration
    m_PhysicsManager.runPhysics(deltaTime); 
    m_ProjectileManager.integrateGlobal(deltaTime);
    m_KeyHandler.processContinousInput(deltaTime);
    m_ProjectileManager.setLastFrameTime(deltaTime);
    m_ContactResolver.updateAverageTime(deltaTime);
    m_CameraManager.Update(deltaTime);
}

using Clock = std::chrono::high_resolution_clock;
void Game::run() {
    float lastFrameTime = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        float currentTime = glfwGetTime();
        float deltaTime = currentTime - lastFrameTime;
        lastFrameTime = currentTime;
        update(deltaTime);
        m_DisplayManager.render();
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