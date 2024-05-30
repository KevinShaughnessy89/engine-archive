#ifndef _KEYHANDLING
#define _KEYHANDLING

struct KeyState {
  bool isPressed = false;
  bool isReleased = false;
  int mods; // Optional: Key code for this key
  // ... potentially add fields for modifiers (Ctrl, Shift, etc.)
};

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods);

static KeyState keyState[GLFW_KEY_LAST];

#endif