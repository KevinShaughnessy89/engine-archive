#include "KeyHandling.h"

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    switch (key) {
      case GLFW_KEY_W:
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