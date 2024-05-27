#include <iostream>
#include "/home/kevinshaughnessy89/engine/src/rendering/Util.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Display.h"

int main( int argc, char** argv ) {
  
  GLFWwindow* window;

  // Initialize all the systems
  if( !initGL( argc, argv, window ) ) {
    printf( "Unable to initialize OpenGL\n" );
    return 1;
  }
  else {
    std::cout << "initGL() success\n";
  }
  
  // EVENT LOOP
  while (!glfwWindowShouldClose(window)) {
    
    processInput(window);
    
    init_arrays_buffers();

    render(window);

    glfwPollEvents();
  }

  // Boot down
  glfwTerminate();

  return 0;
}