#include "Display.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "ShaderProgram.h"
#include "Model.h"

void Display::loadMainShader(std::string vertexPath, std::string fragmentPath) {
  mainShader = new ShaderProgram(vertexPath, fragmentPath);
}

void Display::loadLightShader(std::string vertexPath, std::string fragmentPath) {
  lightShader = new ShaderProgram(vertexPath, fragmentPath);
}

ShaderProgram* Display::getMainShader() {
  return mainShader;
}

ShaderProgram* Display::getLightShader() {
  return lightShader;
}

void Display::render() {  
 
}

void Display::setViewPosition() {
  glUniform3fv(glGetUniformLocation(mainShader->ID, "viewPos"), 1, glm::value_ptr(CameraManager.getCameraForward()));
}
