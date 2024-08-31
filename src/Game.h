#ifndef _GAME
#define _GAME

class Core;

#define glCheckError() glCheckError_(__FILE__, __LINE__)

class Game {

    private:
        GLFWwindow* window;
        Core* systemCore;
    public:
        Game();
        bool initGL(int argc, char **argv);
        void run();
        void update(float duration);
        GLenum glCheckError_(const char *file, int line);


};

#endif