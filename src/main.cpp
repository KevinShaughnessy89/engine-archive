#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Util.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include "/home/kevinshaughnessy89/engine/src/MouseHandling.h"

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

const long MS_PER_TICK = 1000 / 60;

int main( int argc, char** argv ) {
  
  GLFWwindow* window;
  KeyHandling _KeyHandler;
  MouseHandling _MouseHandler;

  if( !initGL( argc, argv, window, &_KeyHandler, &_MouseHandler ) ) {
    printf( "Unable to initialize OpenGL\n" );
    return 1;
  }
  else {
    std::cout << "initGL() success\n";
  }
  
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

  // EVENT LOOP
    while (!glfwWindowShouldClose(window)) {
        update();
        render(window);
        glfwPollEvents();
    }

  glfwTerminate();

  return 0;
}