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

#define glCheckError() glCheckError_(__FILE__, __LINE__)

bool initGL( int argc, char** argv, GLFWwindow* &window );

bool loadMedia();

void init_arrays_buffers();

void render(GLFWwindow* window);

GLenum glCheckError_(const char *file, int line);

void processInput(GLFWwindow *window);

void mouseMovement(GLFWwindow*, double xposIn, double yposIn);

void framebuffer_size_callback(GLFWwindow* window, int width, int height);


#endif