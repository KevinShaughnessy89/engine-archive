#ifndef _SHADERPROGRAM
#define _SHADERPROGRAM

#include "IOpenGL.h"
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

class ShaderProgram {

public:

    GLuint ID;  
    ShaderProgram(std::string vertexPath, std::string fragmentPath, std::string geometryPath = "");
    void use();
    void setBool(const std::string &name, bool value);
    void setInt(const std::string &name, int value);
    void setFloat(const std::string &name, float value);
    void setVec2(const std::string &name, const glm::vec2 &value);
    void setVec2(const std::string &name, float x, float y);
    void setVec3(const std::string &name, const glm::vec3 &value);
    void setVec3(const std::string &name, float x, float y, float z);
    void setVec4(const std::string &name, const glm::vec4 &value);
    void setVec4(const std::string &name, float x, float y, float z, float w);
    void setMat2(const std::string &name, const glm::mat2 &mat);
    void setMat3(const std::string &name, const glm::mat3 &mat);
    void setMat4(const std::string &name, const glm::mat4 &mat);

private:
    void checkCompileErrors(GLuint shader, std::string type);
};

#endif