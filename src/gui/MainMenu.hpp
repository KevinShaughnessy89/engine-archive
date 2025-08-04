#pragma once

#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <imgui.h>

#include "core/PrecompiledHeader.hpp"

enum class GameState { MAIN_MENU, RUNNING, LOADING, QUIT };
class GLFWwindow;

class MainMenu {
   public:
    MainMenu() = default;
    GameState renderMainMenu();
    GLFWwindow* window;
    GameState renderLoadingScreen(float loadingProgress);
    void init(GLFWwindow* window);
    void close();

   private:
};
