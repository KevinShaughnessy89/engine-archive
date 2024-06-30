#include "Display.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "ShaderProgram.h"
#include "Model.h"

void Display::loadShader(std::string vertexPath, std::string fragmentPath) {
  shader = new ShaderProgram(vertexPath, fragmentPath);
}

ShaderProgram* Display::getShader() {
  return shader;
}

void Display::render() {  
 
}

void Display::setViewPosition(Camera* _CameraManager) {
  glUniform3fv(glGetUniformLocation(mainShader->ID, "viewPos"), 1, glm::value_ptr(_CameraManager->getCameraForward()));
}
