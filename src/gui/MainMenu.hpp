#pragma once

#include <GLFW/glfw3.h>
#include "imgui.hpp"
#include "imgui_impl_glfw.hpp"
#include "imgui_impl_opengl3.hpp"

class MainMenu {
public:
    ~MainMenu();

    void init(GLFWwindow* window);
    void render();
    bool shouldStartGame() const { return m_startGame; }
    bool shouldExitGame() const { return m_exitGame; }

private:
    void loadBackgroundTexture(const char* path);
    void renderBackground();

    GLFWwindow* m_window;
    Texture backGroundTexture;
    MeshRenderer* mainMenuMesh;
    bool m_startGame;
    bool m_exitGame;
    // Add any other menu state variables here
};

