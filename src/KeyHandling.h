#ifndef _KEYHANDLING
#define _KEYHANDLING

#include <GLFW/glfw3.h>
#include <iostream>
#include <ostream>

#define ENABLE_KEYBOARD_DEBUG_VARIABLES

extern bool keyboardReady;
extern bool keyboardHeld;
inline void keyboardReady_true() { keyboardReady = true; }
inline void keyboardReady_false() { keyboardReady = false; }
inline void keyboardHeld_true() { keyboardHeld = true; }
inline void keyboardHeld_false() { keyboardHeld = false; }

struct KeyState {
  bool isPressed = false;
  bool isReleased = false;
  int mods; // Optional: Key code for this key
  // ... potentially add fields for modifiers (Ctrl, Shift, etc.)
};

extern KeyState keyState[GLFW_KEY_LAST];

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods);

void DEBUGVARIABLES_KEYBOARD();

#endif