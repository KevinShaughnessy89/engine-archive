#include "MainMenu.hpp"

GameState MainMenu::render() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();

    ImGui::NewFrame();
    
    ImGui::GetIO().MouseDrawCursor = true;

    ImGui::SetNextWindowBgAlpha(1.0f); // Fully opaque

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);
    
    ImGui::Begin("Main Menu", nullptr,
                 ImGuiWindowFlags_NoTitleBar |
                 ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoScrollbar |
                 ImGuiWindowFlags_NoCollapse |
                 ImGuiWindowFlags_NoBringToFrontOnFocus |
                 ImGuiWindowFlags_NoNavFocus);


    ImGui::Text("Engine");

    // Center the button using spacing
    ImVec2 newWindowSize = ImGui::GetWindowSize(); // size of current ImGui window content area

    ImVec2 buttonSize(200, 50);
    ImVec2 enterButtonCenter = newWindowSize;
    enterButtonCenter.x = newWindowSize.x / 2.0f - 0.50f * buttonSize.x;
    enterButtonCenter.y = newWindowSize.y / 2.0f - 0.50f * buttonSize.y;

    ImGui::SetCursorPos(enterButtonCenter);


    if (ImGui::Button("Enter Game", buttonSize)) {
        return GameState::RUNNING;
    }

    float padding = 10.0f;

    ImGui::SetCursorPos(
        ImVec2(enterButtonCenter.x, enterButtonCenter.y + buttonSize.y + padding)
    );
    
    if (ImGui::Button("Exit Game", buttonSize)) {
        return GameState::QUIT;
    }

    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    
    return GameState::MAIN_MENU;
}

void MainMenu::init(GLFWwindow* window) {
    ImGui::CreateContext();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 420");

    ImGuiIO& io = ImGui::GetIO();
    ImGui::StyleColorsDark();
}

void MainMenu::close() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}