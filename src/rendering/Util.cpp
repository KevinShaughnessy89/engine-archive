#include "Util.h"
#include "ShaderProgram.h"
#include "Display.h"
#include "Camera.h"
#include "ResourceManager.h"
#include "LightManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include "/home/kevinshaughnessy89/engine/src/MouseHandling.h"


using Clock = std::chrono::high_resolution_clock;

std::string vertexPath_main   = "/home/kevinshaughnessy89/engine/src/rendering/shaders/glPosition.vertex";
std::string fragmentPath_main = "/home/kevinshaughnessy89/engine/src/rendering/shaders/fragColor.fragment";
std::string fragmentPath_light = "/home/kevinshaughnessy89/engine/src/rendering/shaders/lightsource.fragment";
std::string objectPath   = "/home/kevinshaughnessy89/engine/assets/objects.json";
std::string projectilePath   = "/home/kevinshaughnessy89/engine/assets/projectiles.json";
std::string lightPath   = "/home/kevinshaughnessy89/engine/assets/lights.json";
std::string cameraPath = "/home/kevinshaughnessy89/engine/assets/camera.json";

Display* _DisplayManager;
ResourceManager* _ResourceManager;
PhysicsManager* _PhysicsManager;
ProjectileManager* _ProjectileManager;
CollisionManager* _CollisionManager;
LightManager* _LightManager;
Camera* _CameraManager;

GLuint VBO, VAO;

// Global variables
float lastFrameTime = 0; // zero on pass through first frame, affects things
float movementSpeed = 2;
bool  firstMouse    = true;

// mouse input variables
float lastX         = SCREEN_WIDTH / 2;
float lastY         = SCREEN_HEIGHT / 2;

bool initGL(int argc, char **argv, GLFWwindow* &window, KeyHandling* _KeyHandler, MouseHandling* _MouseHandler) {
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

  _DisplayManager = new Display();
  _DisplayManager->loadMainShader(vertexPath_main, fragmentPath_main);
  _DisplayManager->loadLightShader(vertexPath_main, fragmentPath_light);

  _PhysicsManager = new PhysicsManager();
  _ProjectileManager = new ProjectileManager(_CameraManager);
  _CameraManager = new Camera();
  _LightManager = new LightManager();

  _KeyHandler->addObserver(_CameraManager);
  _MouseHandler->addObserver(_ProjectileManager);
  
  _ResourceManager = new ResourceManager(objectPath, projectilePath, lightPath, cameraPath);
  // have ResourceManager take constructor arguments for other managers like CollisionManager. It's cleaner.
  _ResourceManager->buildObjects(_PhysicsManager);
  _ResourceManager->buildProjectiles(_ProjectileManager);
  _ResourceManager->buildLightSources(_LightManager);
  _ResourceManager->setCameraValues(_CameraManager);
  _LightManager->initUBOs();


  _ResourceManager->getAssetRegistryInfo();
  _PhysicsManager->printObjectLibrary();

  _CollisionManager = new CollisionManager(_PhysicsManager, _ProjectileManager, _CameraManager);
  
  return true;
}

long getCurrentTimeMillis() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

void update() {
  auto startFrameTime = Clock::now();

  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  // this could all be delegated to a integrator object etc
  _PhysicsManager->runPhysics(lastFrameTime); 
  _ProjectileManager->integrateGlobal(lastFrameTime);
  
  _CollisionManager->ProcessCollisions(lastFrameTime);  
  
  _DisplayManager->setViewPosition(_CameraManager);
  _LightManager->Draw(_DisplayManager->getMainShader());
  _PhysicsManager->drawObjects(_DisplayManager->getMainShader());
  _ProjectileManager->drawProjectiles(_DisplayManager->getMainShader());
   _CameraManager->sendMatricesToShader();

  auto endFrameTime  = Clock::now();
  auto frameDuration = std::chrono::duration_cast<std::chrono::milliseconds>(endFrameTime - startFrameTime);
  lastFrameTime = (float)frameDuration.count() / 1e3;

  _ProjectileManager->setLastFrameTime(lastFrameTime);
}

void render(GLFWwindow* window) {  
  glfwSwapBuffers(window);
}

// processes input received from a mouse input system. Expects the offset value in both the x and y direction.
void mouse_callback(GLFWwindow*, double xposIn, double yposIn) {
    
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    
    if (firstMouse == true) {
        lastX      = xpos;
        lastY      = ypos;
        firstMouse = false;
    }

    float xoffset = lastX - xpos;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    float pitchFactor = cos(glm::abs(xoffset));   
    _CameraManager->setYaw(_CameraManager->getYaw() + glm::radians(xoffset));
    _CameraManager->setPitch(_CameraManager->getPitch() + glm::radians(yoffset));

    // update Front, Right and Up Vectors using the updated Euler angles
    _CameraManager->Update();
}

#define glCheckError() glCheckError_(__FILE__, __LINE__)
GLenum glCheckError_(const char *file, int line) {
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