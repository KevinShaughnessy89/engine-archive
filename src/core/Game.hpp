#ifndef _GAME
#define _GAME

#include "core/KeyObserver.hpp"
#include "gui/MainMenu.hpp"

class Core;

#define glCheckError() glCheckError_(__FILE__, __LINE__)

class Game : public KeyObserver {

    private:
        GLFWwindow* window;
        Core* systemCore;
    public:
        Game();
        bool init(int argc, char **argv);
        void run();
        void update(float deltaTime, float currentTime);
        void onKeyEvent(int key, int scancode, int action, int mods) override;
        void onContinuousInput(float currentTime, const KeyHandling& keyHandler) override;
        static void focus_callback(GLFWwindow* window, int focused);
        GLenum glCheckError_(const char *file, int line);
        static GameState state;
        MainMenu mainMenu;
        bool isInitializationComplete = false;


};

#endif