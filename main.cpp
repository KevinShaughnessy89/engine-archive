#define GLEW_STATIC
#include <iostream>
#include "/home/kevinshaughnessy89/engine/src/rendering/Util.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Display.h"

int main( int argc, char** argv ) {
  
  GLFWwindow* window;

  if( !initGL( argc, argv, window ) ) {
    printf( "Unable to initialize OpenGL\n" );
    return 1;
  }
  else {
    std::cout << "initGL() success\n";
  }

  while (!glfwWindowShouldClose(window)) {
    init_arrays_buffers();
    render();
    glfwSwapBuffers(window);
  }

  return 0;
}