#include "KeyHandling.h"

bool keyboardReady = true;
bool keyboardHeld = false;

KeyState keyState[GLFW_KEY_LAST];

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
  if (key >= 0 && key < GLFW_KEY_LAST) { // Check for valid key code range
      switch (action) {
        case GLFW_PRESS:
            keyState[key].isPressed = true;
            keyState[key].isReleased = false;
            keyboardReady_true(); // have to manually set the keyboard for ready/not ready depending on where you are in the program
            keyboardHeld_true();
            break;
        case GLFW_RELEASE:
            keyState[key].isPressed = false;
            keyState[key].isReleased = true;
            keyboardHeld_false();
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