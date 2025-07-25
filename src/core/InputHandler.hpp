#ifndef _INPUTHANDLER
#define _INPUTHANDLER
#include "core/PrecompiledHeader.hpp"

class KeyHandling;
class MouseHandling;
class KeyObserver;
class MouseObserver;

class InputHandler {

    public:
        InputHandler();
        static void keyboard_callback_(GLFWwindow* window, int key, int scancode, int action, int mods);
        static void mouseButton_callback_(GLFWwindow* window, int button, int action, int mods);
        static void mouseCursor_callback_(GLFWwindow* window, double xposIn, double yposIn);
        void keyboard_callback(int key, int scancode, int action, int mods);
        void mouseButton_callback(int button, int action, int mods);
        void mouseCursor_callback(double xposIn, double yposIn);
        void processContinuousKeyboardInput(float deltaTime);
        void addMouseObserver(MouseObserver* observer);
        void removeMouseObserver(MouseObserver* observer);
        void addKeyObserver(KeyObserver* observer);
        void removeKeyObserver(KeyObserver* observer);

        static GLFWmousebuttonfun g_ImGuiMouseButtonCallback;
        static GLFWcursorposfun g_ImGuiCursorPosCallback;
    private:
        KeyHandling* m_KeyHandler;
        MouseHandling* m_MouseHandler;
};

#endif