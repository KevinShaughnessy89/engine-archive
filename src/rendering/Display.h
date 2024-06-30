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
            delete shader;
        }
        ShaderProgram* getShader();
        void loadShader(std::string vertexPath, std::string fragmentPath);
        void render();
        void setViewPosition(Camera* _CameraManager);
        ShaderProgram* shader;

};

#endif