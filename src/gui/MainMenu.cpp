#include "MainMenu.hpp"
#include "rendering/Mesh.hpp"
#include "rendering/Texture.hpp"

MainMenu::MainMenu(GLFWwindow* window) 
    : m_window(window), m_startGame(false), m_exitGame(false) {
    // // Initialize ImGui
    // IMGUI_CHECKVERSION();
    // ImGui::CreateContext();
    // ImGui_ImplGlfw_InitForOpenGL(window, true);
    // ImGui_ImplOpenGL3_Init("#version 330");

    // // Load background texture
    // Texture.loadTexturesFromDirectory("home/kevinshaughnessy89/engine/assets/menu/");
    // mainMenuMesh = new MeshRenderer();
    // mainMenuMesh->setQuad();
}

MainMenu::~MainMenu() {
    // // Cleanup
    // ImGui_ImplOpenGL3_Shutdown();
    // ImGui_ImplGlfw_Shutdown();
    // ImGui::DestroyContext();
    // glDeleteTextures(1, &m_backgroundTexture);
}

void MainMenu::render() {
    // ImGui_ImplOpenGL3_NewFrame();
    // ImGui_ImplGlfw_NewFrame();
    // ImGui::NewFrame();

    // // Render background
    // renderBackground();

    // // Center the window
    // ImGuiViewport* viewport = ImGui::GetMainViewport();
    // ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    // ImGui::SetNextWindowSize(ImVec2(300, 200));

    // // Remove window padding
    // ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

    // ImGui::Begin("Menu", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

    // // Calculate button sizes and positions
    // float buttonWidth = 200;
    // float buttonHeight = 50;
    // ImVec2 windowSize = ImGui::GetWindowSize();
    // float startY = (windowSize.y - 2 * buttonHeight - 10) / 2; // 10 is the gap between buttons

    // // Center and draw the "Start" button
    // ImGui::SetCursorPos(ImVec2((windowSize.x - buttonWidth) / 2, startY));
    // if (ImGui::Button("Start", ImVec2(buttonWidth, buttonHeight))) {
    //     m_startGame = true;
    // }

    // // Center and draw the "Exit" button
    // ImGui::SetCursorPos(ImVec2((windowSize.x - buttonWidth) / 2, startY + buttonHeight + 10));
    // if (ImGui::Button("Exit", ImVec2(buttonWidth, buttonHeight))) {
    //     m_exitGame = true;
    // }

    // ImGui::End();

    // ImGui::PopStyleVar();

    // // Render
    // ImGui::Render();
    // ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void MainMenu::renderBackground() {
    // Display.getMenuShader()->use();
    // Texture.getTexture("main_menu_background.png").bindTexture(Display.getMenuShader())
    // mainMenuMesh->render();
}