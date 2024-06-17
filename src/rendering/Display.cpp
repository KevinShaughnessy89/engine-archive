#include "Display.h"

void Display::loadMainShader(std::string vertexPath, std::string fragmentPath) {
  ShaderManager_main = new ShaderProgram(vertexPath, fragmentPath);
}

void Display::loadLightShader(std::string vertexPath, std::string fragmentPath) {
  ShaderManager_light = new ShaderProgram(vertexPath, fragmentPath);
}

ShaderProgram* Display::getMainShader() {
  return ShaderManager_main;
}

ShaderProgram* Display::getLightShader() {
  return ShaderManager_light;
}

void Display::render() {  
 
}
