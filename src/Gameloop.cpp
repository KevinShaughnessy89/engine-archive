#include <iostream>
#include "/home/kevinshaughnessy89/engine/src/rendering/Util.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Display.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include "/home/kevinshaughnessy89/engine/src/physics/World.h"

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
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

  // EVENT LOOP
    while (!glfwWindowShouldClose(window)) {
        _WorldManager.printObjectLibrary();
        _WorldManager.applyGravity();
        update();
        render(window);
        glfwPollEvents();
    }

  glfwTerminate();

  return 0;
}