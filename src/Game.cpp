#include "Game.h"
#include "Config.h"

// Global variables
float lastFrameTime = 0; // zero on pass through first frame, affects things
float movementSpeed = 2;
bool  firstMouse    = true;

// mouse input variables
float lastX         = SCREEN_WIDTH / 2;
float lastY         = SCREEN_HEIGHT / 2;


bool Game::initGL(int argc, char **argv, GLFWwindow* &window, KeyHandling* _KeyHandler, MouseHandling* _MouseHandler) {
    if (!glfwInit()) {
        std:: cout <<"Error initializing glfw...\n";
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    window = glfwCreateWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "engine", NULL, NULL);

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
    glViewport(0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT);
    // Initialize clear color
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    std:: cout << glGetString(GL_VERSION) << std:: endl;

    // DISPLAY
    DisplayManager.loadMainShader(CONFIG::VertexPath, CONFIG:FragmentPath);
    // EVENT HANDLING
    KeyHandler.addObserver(_CameraManager);
    MouseHandler.addObserver(_ProjectileManager);
    // ASSET MANAGEMENT
    _ResourceManager->buildObjects(PhysicsManager);
    _ResourceManager->buildProjectiles(ProjectileManager);
    _ResourceManager->buildLightSources(LightManager);
    _ResourceManager->setCameraValues(CameraManager);
    _LightManager->initUBOs();
    // WINDOW AND CALLBACKS
    glfwSetWindowUserPointer(window, &_KeyHandler);
    auto keyboardCallback = [](GLFWwindow* window, int key, int scancode, int action, int mods) {
    KeyHandling* handler = static_cast<KeyHandling*>(glfwGetWindowUserPointer(window));
    handler->keyboard_callback(key, scancode, action, mods);
    };

    glfwSetWindowUserPointer(window, &_MouseHandler);
    auto mouseButtonCallback = [](GLFWwindow* window, int button, int action, int mods) {
    MouseHandling* handler = static_cast<MouseHandling*>(glfwGetWindowUserPointer(window));
    handler->mouseButton_callback(button, action, mods);
    };

    glfwSetKeyCallback(window, keyboardCallback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    //_ResourceManager->getAssetRegistryInfo();
    //_PhysicsManager->printObjectLibrary();

    return true;
}

using Clock = std::chrono::high_resolution_clock;
void Game::update() {
    auto startFrameTime = Clock::now();

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // this could all be delegated to a integrator object etc
    PhysicsManager.runPhysics(lastFrameTime); 
    ProjectileManager.integrateGlobal(lastFrameTime);

    CollisionManager.ProcessCollisions(lastFrameTime);  

    DisplayManagersetViewPosition(_CameraManager);
    LightManagerDraw(_DisplayManager->getMainShader());
    PhysicsManagerdrawObjects(_DisplayManager->getMainShader());
    ProjectileManagerdrawProjectiles(_DisplayManager->getMainShader());
    CameraManagersendMatricesToShader();

    auto endFrameTime  = Clock::now();
    auto frameDuration = std::chrono::duration_cast<std::chrono::milliseconds>(endFrameTime - startFrameTime);
    lastFrameTime = (float)frameDuration.count() / 1e3;

    ProjectileManager.setLastFrameTime(lastFrameTime);
}

void Game::render(GLFWwindow* window) {  
  glfwSwapBuffers(window);
}

void Game::run() {
    while (!glfwWindowShouldClose)
}