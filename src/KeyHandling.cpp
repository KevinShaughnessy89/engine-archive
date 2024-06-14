#include "KeyHandling.h"

KeyState keyState[GLFW_KEY_LAST];
MouseButtonState mouseButtonState[GLFW_MOUSE_BUTTON_LAST];

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
  if (key >= 0 && key < GLFW_KEY_LAST) { // Check for valid key code range
      switch (action) {
        case GLFW_PRESS:
            keyState[key].isPressed = true;
            keyState[key].isReleased = false;
            break;
        case GLFW_RELEASE:
            keyState[key].isPressed = false;
            break;
        default:
        // Handle other actions (optional)
            break;
        }
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button >= 0 && button < GLFW_MOUSE_BUTTON_LAST) { // Check for valid key code range
        switch (action) {
            case GLFW_PRESS:
                mouseButtonState[button].isPressed = true;
                mouseButtonState[button].isReleased = false;
                break;
            case GLFW_RELEASE:
                mouseButtonState[button].isPressed = false;
                mouseButtonState[button].isReleased = true;
                break;
            default:
            // Handle other actions (optional)
                break;
        }
     }
}


//std::unordered_set<std::string> outputHistory_;
void DEBUGVARIABLES_KEYBOARD() {
    for (int i = 0; i < GLFW_KEY_LAST; i++ ) {
        if (keyState[i].isPressed == true) {
            std::cout << "Key press at GLFW enum: " << i << " isPressed = " << keyState[i].isPressed
            << " isReleased = " << keyState[i].isReleased << std::endl;
        }
    }
}