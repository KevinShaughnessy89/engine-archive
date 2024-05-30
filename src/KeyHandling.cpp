#include "KeyHandling.h"

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    switch (key) {
        case GLFW_KEY_W:
            if (action == GLFW_PRESS) {
            keyState[GLFW_KEY_W].isPressed = true;
            } else if (action == GLFW_RELEASE) {
                keyState[GLFW_KEY_W].isPressed = false;
            }
            break;
        }
            // break;
        case GLFW_KEY_A:
            if (action == GLFW_PRESS) {
            keyState[GLFW_KEY_A].isPressed = true;
            } else if (action == GLFW_RELEASE) {
                keyState[GLFW_KEY_A].isPressed = false;
            }
            break;
        }
        case GLFW_KEY_S:
            if (action == GLFW_PRESS) {
            keyState[GLFW_KEY_S].isPressed = true;
            } else if (action == GLFW_RELEASE) {
                keyState[GLFW_KEY_S].isPressed = false;
            }
        }
            //break;
            if (action == GLFW_PRESS) {
            keyState[GLFW_KEY_D].isPressed = true;
            } else if (action == GLFW_RELEASE) {
                keyState[GLFW_KEY_D].isPressed = false;
            }
            break;
        }      
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, true);
            break;
    }
    }