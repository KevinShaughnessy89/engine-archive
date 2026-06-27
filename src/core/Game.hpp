#pragma once

#include "core/FixedRateClock.hpp"
#include "core/KeyObserver.hpp"
#include "core/PrecompiledHeader.hpp"
#include "gui/MainMenu.hpp"
#include "rendering/CameraController.hpp"

class Core;

#define glCheckError() glCheckError_(__FILE__, __LINE__)

class Game : public KeyObserver {
   private:
    GLFWwindow* window;
    Core* systemCore;
    CameraController cameraController;

   public:
    Game();
    bool init();
    void run();
    void update(double deltaTime, double currentTime);
    void updateWorld(double deltaTime, double currentTime);
    void runMainMenu();
    GameState updateLoading();
    GameState updateMenu();
    void onKeyEvent(int key, int scancode, int action, int mods) override;
    void onContinuousInput(double currentTime, const KeyHandling& keyHandler) override;
    static void focus_callback(GLFWwindow* window, int focused);
    GLenum glCheckError_(const char* file, int line);
    static GameState state;
    MainMenu mainMenu;
    FixedRateClock* clock120;
    FixedRateClock* clock240;
    bool clocksStarted = false;
    bool isInitializationComplete = false;
};