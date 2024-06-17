#ifndef _DISPLAY
#define _DISPLAY

#include "IOpenGL.h"
#include "ShaderProgram.h"
#include "Model.h"

class Display {

    public:
        Display() {}
        ~Display() {
            delete ShaderManager;
        }

        void loadShader(std::string vertexPath, std::string fragmentPath);
        void render();
        ShaderProgram* getShader();
        ShaderProgram* ShaderManager_main;
        ShaderProgram* ShaderProgram_light;

    private:
};

#endif