#pragma once

#include "core/PrecompiledHeader.hpp"

class Texture;
class Mesh;

// #include <GLFW/glfw3.h>
// #include "imgui.hpp"
// #include "imgui_impl_glfw.hpp"
// #include "imgui_impl_opengl3.hpp"

class MainMenu {
public:
    
    MainMenu(GLFWwindow* window);
    ~MainMenu();
    void render();
    bool shouldStartGame() const { return m_startGame; }
    bool shouldExitGame() const { return m_exitGame; }

private:
    void loadBackgroundTexture(const char* path);
    void renderBackground();

    GLFWwindow* m_window;
    Texture* backGroundTexture;
    Mesh* mainMenuMesh;
    bool m_startGame;
    bool m_exitGame;
    // Add any other menu state variables here
};

