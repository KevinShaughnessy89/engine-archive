#pragma once

#include "core/PrecompiledHeader.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"

inline void toggleFullscreen(GLFWwindow* window) {
    static int windowedX, windowedY, windowedWidth, windowedHeight;
    static bool isFullscreen = false;

    GLFWmonitor* primary = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(primary);

    if (!isFullscreen) {
        // Save windowed mode position and size
        glfwGetWindowPos(window, &windowedX, &windowedY);
        glfwGetWindowSize(window, &windowedWidth, &windowedHeight);

        // Switch to fullscreen
        glfwSetWindowMonitor(window, primary, 0, 0, mode->width, mode->height, mode->refreshRate);
        glViewport(0, 0, mode->width, mode->height);
    } else {
        // Switch back to windowed mode with previous size/position
        glfwSetWindowMonitor(window, NULL, windowedX, windowedY, windowedWidth, windowedHeight, 0);
        glViewport(0, 0, windowedWidth, windowedHeight); // update for windowed
    }
    Display.updateProjectionMatrices(mode->width, mode->height);
    isFullscreen = !isFullscreen;
}
