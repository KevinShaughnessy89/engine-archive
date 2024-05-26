#include "Util.h"

std::string vertexPath = "/home/kevinshaughnessy89/engine/src/rendering/glPosition.vertex";
std::string fragmentPath =  "/home/kevinshaughnessy89/engine/src/rendering/color.fragment";
Display DisplayManager;

Model *ourModel;

float vertices[] = {
  0.5f,  0.5f, 0.0f,   1.0f, 1.0f, // top right
  0.5f, -0.5f, 0.0f,   1.0f, 0.0f, // bottom right
  -0.5f, -0.5f, 0.0f,   0.0f, 0.0f, // bottom left
  -0.5f,  0.5f, 0.0f,   0.0f, 1.0f  // top left 
};

unsigned int indices[] = {
    0, 1, 3, // first triangle
    1, 2, 3  // second triangle
};

unsigned int VBO, VAO, EBO;

GLenum glCheckError_(const char *file, int line)
{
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
 

// Global variables
float lastFrameTimeLength = 0.0f;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);


bool initGL(int argc, char **argv, GLFWwindow* &window) {

  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  // Initialize GLEW
  
  window = glfwCreateWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "engine", NULL, NULL);
    if (window == NULL)
    {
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
   glCheckError();

  stbi_set_flip_vertically_on_load(true);
  
  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  //glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

  // Set the viewport
  glViewport(0.f, 0.f, SCREEN_WIDTH, SCREEN_HEIGHT);
  // Initialize clear color
  glClearColor(0.f, 0.f, 0.f, 1.f);

  glEnable(GL_DEPTH_TEST);

  DisplayManager.loadShader(vertexPath, fragmentPath);
  DisplayManager.getShader()->use();
  ourModel = new Model("/home/kevinshaughnessy89/engine/assets/models/backpack.obj");
  
  return true;
}


/*void update() {

  using Clock = std::chrono::high_resolution_clock;
  auto startFrameTime = Clock::now();
  
  CameraManager.sendMatricesToShader();

  auto endFrameTime = Clock::now();
  auto frameDuration = std::chrono::duration_cast<std::chrono::microseconds>(endFrameTime - startFrameTime);
  lastFrameTimeLength = (float)frameDuration.count();
}*/

void init_arrays_buffers() {

  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);
  glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);

  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  // position attribute
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
  glEnableVertexAttribArray(0);
}

void render() {  
  glBindVertexArray(VAO);

  glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

  //ourModel->Draw(*DisplayManager.getShader());
 
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

