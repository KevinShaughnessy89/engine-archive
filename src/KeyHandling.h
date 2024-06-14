#ifndef _KEYHANDLING
#define _KEYHANDLING

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

//#define ENABLE_KEYBOARD_DEBUG_VARIABLES

struct KeyState {
  bool isPressed = false;
  bool isReleased = false;
  int mods; // Optional: Key code for this key
  // ... potentially add fields for modifiers (Ctrl, Shift, etc.)
};

struct MouseButtonState{ 
  bool isPressed = false;
  bool isReleased = false;
  int mods;
};

extern KeyState keyState[GLFW_KEY_LAST];
extern MouseButtonState mouseButtonState[GLFW_MOUSE_BUTTON_LAST];

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void mouse_callback(GLFWwindow*, double xposIn, double yposIn);

void DEBUGVARIABLES_KEYBOARD();

#endif