struct KeyState {
  bool isPressed;
  bool isReleased;
  int keyCode; // Optional: Key code for this key
  // ... potentially add fields for modifiers (Ctrl, Shift, etc.)
};

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods);