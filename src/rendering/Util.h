#ifndef _UTIL
#define _UTIL

#include "IOpenGL.h"
#include "Model.h"
#include <iostream>
#include <experimental/filesystem>
#include <chrono>
#include "ShaderProgram.h"
#include "Display.h"
#include "Camera.h"
#include "ResourceManager.h"
#include "/home/kevinshaughnessy89/engine/Gamelooop.h"
//#include "/home/kevinshaughnessy89/engine/src/physics/ObjectForceRegistry.h"


bool initGL( int argc, char** argv, GLFWwindow* &window );

void update();

void render(GLFWwindow* window);

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods);

void mouse_callback(GLFWwindow*, double xposIn, double yposIn);

void framebuffer_size_callback(GLFWwindow* window, int width, int height);

GLenum glCheckError_(const char *file, int line);

#endif