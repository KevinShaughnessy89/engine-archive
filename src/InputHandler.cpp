#include "InputHandler.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include "/home/kevinshaughnessy89/engine/src/MouseHandling.h"

InputHandler::InputHandler() {
    m_KeyHandler = new KeyHandling();
    m_MouseHandler = new MouseHandling();
}

void InputHandler::keyboard_callback_(GLFWwindow* window, int key, int scancode, int action, int mods) {
    InputHandler* inputHandler = static_cast<InputHandler*>(glfwGetWindowUserPointer(window));
    inputHandler->keyboard_callback(key, scancode, action, mods);
}

void InputHandler::mouseButton_callback_(GLFWwindow* window, int button, int action, int mods) {
    InputHandler* inputHandler = static_cast<InputHandler*>(glfwGetWindowUserPointer(window));
    inputHandler->mouseButton_callback(button, action, mods);
}

void InputHandler::mouseCursor_callback_(GLFWwindow* window, double xposIn, double yposIn) {
    InputHandler* inputHandler = static_cast<InputHandler*>(glfwGetWindowUserPointer(window));
    inputHandler->mouseCursor_callback(xposIn, yposIn);
}

void InputHandler::keyboard_callback(int key, int scancode, int action, int mods) {
    m_KeyHandler->keyboard_callback(key, scancode, action, mods);
}

void InputHandler::mouseButton_callback(int button, int action, int mods) {
    m_MouseHandler->mouseButton_callback(button, action, mods);
}

void InputHandler::mouseCursor_callback(double xposIn, double yposIn) {
    m_MouseHandler->mouseCursor_callback(xposIn, yposIn);
}