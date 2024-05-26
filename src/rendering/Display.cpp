#include "Display.h"

void Display::loadShader(std::string vertexPath, std::string fragmentPath) {
  ShaderManager = new ShaderProgram(vertexPath, fragmentPath);
}

ShaderProgram* Display::getShader() {
  return ShaderManager;
}

void Display::render() {  
 
}
