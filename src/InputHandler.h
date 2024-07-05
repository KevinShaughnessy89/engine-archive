#ifndef _INPUTHANDLER
#define _INPUTHANDLER
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class KeyHandling;
class MouseHandling;

class InputHandler {

    public:
        InputHandler(KeyHandling& extKeyHandler, MouseHandling& extMouseHandler) : 
        m_KeyHandler(extKeyHandler), m_MouseHandler(extMouseHandler) {}
        static void keyboard_callback_(GLFWwindow* window, int key, int scancode, int action, int mods);
        static void mouseButton_callback_(GLFWwindow* window, int button, int action, int mods);
        static void mouseCursor_callback_(GLFWwindow* window, double xposIn, double yposIn);
        void keyboard_callback(int key, int scancode, int action, int mods);
        void mouseButton_callback(int button, int action, int mods);
        void mouseCursor_callback(double xposIn, double yposIn);

    private:
        KeyHandling& m_KeyHandler;
        MouseHandling& m_MouseHandler;
};

#endif