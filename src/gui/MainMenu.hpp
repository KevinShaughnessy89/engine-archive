#pragma once

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include "core/PrecompiledHeader.hpp"

enum class GameState {
    MAIN_MENU,
    RUNNING,
    QUIT
};

class MainMenu {


    public:
        MainMenu() = default;
        GameState render();
        void init(GLFWwindow* window);
        void close();

    private:

};



