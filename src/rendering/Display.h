#ifndef _DISPLAY
#define _DISPLAY

#include "IOpenGL.h"
class Camera;
class ShaderProgram;
class Model;

class Display {

    public:
        Display() {}
        ~Display() {
            delete mainShader;
            delete lightShader;
        }
        ShaderProgram* getMainShader();
        ShaderProgram* getLightShader();
        void loadMainShader(std::string vertexPath, std::string fragmentPath);
        void loadLightShader(std::string vertexPath, std::string fragmentPath);
        void render();
        void setViewPosition();
        ShaderProgram* mainShader;
        ShaderProgram* lightShader;

};

#endif