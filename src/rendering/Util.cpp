#include "Util.h"

using Clock = std::chrono::high_resolution_clock;

std::string vertexPath = "/home/kevinshaughnessy89/engine/src/rendering/glPosition.vertex";
std::string fragmentPath =  "/home/kevinshaughnessy89/engine/src/rendering/color.fragment";
std::string assetsPath = "/home/kevinshaughnessy89/engine/assets/assets.txt";
Display* _DisplayManager;
ResourceManager* _ResourceManager;
//World* _WorldManager;

GLuint VBO, VAO;

// Global variables
float lastFrameTime = 0;  
bool firstMouse = true;

// mouse input variables
float lastX = SCREEN_WIDTH / 2;
float lastY = SCREEN_HEIGHT / 2;
float movementSpeed = 2;

bool initGL(int argc, char **argv, GLFWwindow* &window) {

  if (!glfwInit()) {
    std::cout <<"Error initializing glfw...\n";
  }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  window = glfwCreateWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "engine", NULL, NULL);
  if (window == NULL) {
      std::cout << "Failed to create GLFW window" << std::endl;
      glfwTerminate();
      return -1;
  }
  glfwMakeContextCurrent(window);

  glewExperimental = GL_TRUE; 
  GLenum glewError = glewInit();
  if (glewError != GLEW_OK) {
    printf("Error initializing GLEW! %s\n", glewGetErrorString(glewError));
    return false;
  } 

  stbi_set_flip_vertically_on_load(true);
  
  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetCursorPosCallback(window, mouse_callback);
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
  glfwSetKeyCallback(window, keyboard_callback);

  // Set the viewport
  glViewport(0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT);
  // Initialize clear color
  glClearColor(0.f, 0.f, 0.f, 1.f);

  glEnable(GL_DEPTH_TEST);
  std::cout << glGetString(GL_VERSION) << std::endl;

  _DisplayManager = new Display();
  _DisplayManager->loadShader(vertexPath, fragmentPath);
  _DisplayManager->getShader()->use();
    
 // _WorldManager = new World(); // must be instantiated before _ResourceManager

  _ResourceManager = new ResourceManager(assetsPath);
  _ResourceManager->buildWorldObjects();
  _ResourceManager->getAssetRegistryInfo();

 // _WorldManager->startFrame();
  
  return true;
}

void update() {

  auto startFrameTime = Clock::now();

  // first update forces on objects then integrate
  //_WorldManager->runPhysics(lastFrameTime)
  // then display
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);   
  _ResourceManager->drawWorldObjects(_DisplayManager->getShader());
  _ResourceManager->checkCollision(CameraManager); 
  
  CameraManager.sendMatricesToShader();

  // get tick length
  auto endFrameTime = Clock::now();
  auto frameDuration = std::chrono::duration_cast<std::chrono::milliseconds>(endFrameTime - startFrameTime);
  lastFrameTime = (float)frameDuration.count();
  //std::cout << "LastFrameTime: " << lastFrameTime << std::endl;
}


void render(GLFWwindow* window) {  
  glfwSwapBuffers(window);
}

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    CameraManager.setLastFrameTime(lastFrameTime);
    switch (key) {
      case GLFW_KEY_W:
          CameraManager.moveUp();
          break;
          if (action == GLFW_RELEASE) {
            CameraManager.setAcceleration(glm::vec3(0.0f,0.0f,0.0f));
            break;
        }
         // break;
      case GLFW_KEY_A:
          CameraManager.moveLeft();
          break;
          if (action == GLFW_RELEASE) {
          CameraManager.setAcceleration(glm::vec3(0.0f,0.0f,0.0f));
          break;
        }
          //break; // so it doesn't go straight to windowclose when held down
      case GLFW_KEY_S:
          CameraManager.moveDown();
          break;
          if (key == GLFW_KEY_S && action == GLFW_RELEASE) {
            CameraManager.setAcceleration(glm::vec3(0.0f,0.0f,0.0f));
            break;
        }
          //break;
      case GLFW_KEY_D:
          CameraManager.moveRight();
          break;
          if (action == GLFW_RELEASE) {
            CameraManager.setAcceleration(glm::vec3(0.0f,0.0f,0.0f));
            break;
        }      
          //break;
      case GLFW_KEY_ESCAPE:
          glfwSetWindowShouldClose(window, true);
          break;
    }
}


void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

// processes input received from a mouse input system. Expects the offset value in both the x and y direction.
void mouse_callback(GLFWwindow*, double xposIn, double yposIn) {
    
    // keep view center-screened  

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    
    if (firstMouse == true) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    xoffset *= CameraManager.getMouseSensitivity();
    yoffset *= CameraManager.getMouseSensitivity();

    CameraManager.setYaw(CameraManager.getYaw() + xoffset);
    CameraManager.setPitch(CameraManager.getPitch() + yoffset);

    // make sure that when pitch is out of bounds, screen doesn't get flipped
    if (CameraManager.getPitch() > 89.0f)
        CameraManager.setPitch(89.0f);
    if (CameraManager.getPitch() < -89.0f)
        CameraManager.setPitch(-89.0f);

    // update Front, Right and Up Vectors using the updated Euler angles
    CameraManager.updateOrientationVectors();
    CameraManager.recalculateViewMatrix();
}

#define glCheckError() glCheckError_(__FILE__, __LINE__)
GLenum glCheckError_(const char *file, int line) {
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR)
    {
        std::string error;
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
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}



