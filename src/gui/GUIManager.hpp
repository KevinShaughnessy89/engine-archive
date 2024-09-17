#pragma once

class MainMenu;

class GUIManager {

    public:
        MainMenu* mainMenu;
        
        void init(GLFWwindow* window);
        void runMainMenu() {}
};