#ifndef _SHADERPROGRAM
#define _SHADERPROGRAM

#include "core/PrecompiledHeader.hpp"

class ShaderProgram {

public:

    GLuint ID;
    glm::mat4 viewMatrix;
    glm::mat4 modelMatrix;
    glm::mat4 projectionMatrix;
    glm::mat3 rotationMatrix;
    glm::mat4 translationMatrix;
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
    void setViewMatrix(glm::mat4 viewMatrix) { this->viewMatrix = viewMatrix; }
    void setModelMatrix(glm::mat4 modelMatrix) { this->modelMatrix = modelMatrix; }
    void setProjectionMatrix(glm::mat4 projectionMatrix) { this->projectionMatrix = projectionMatrix; }
    glm::mat4 getViewMatrix() { return viewMatrix; }
    glm::mat4 getModelMatrix() { return modelMatrix; }
    glm::mat4 getProjectionMatrix() { return projectionMatrix; }
    glm::mat4 getBillboardMatrix();


private:
    void checkCompileErrors(GLuint shader, std::string type);
};

#endif