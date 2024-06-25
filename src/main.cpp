#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Util.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

const long MS_PER_TICK = 1000 / 60;

int main( int argc, char** argv ) {
  
  GLFWwindow* window;

  if( !initGL( argc, argv, window ) ) {
    printf( "Unable to initialize OpenGL\n" );
    return 1;
  }
  else {
    std::cout << "initGL() success\n";
  }
  
  glfwSetKeyCallback(window, keyboard_callback);
  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetCursorPosCallback(window, mouse_callback);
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