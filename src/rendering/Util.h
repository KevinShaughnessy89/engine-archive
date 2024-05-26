#ifndef _UTIL
#define _UTIL

#include "IOpenGL.h"
#include "Model.h"
#include <iostream>
#include <experimental/filesystem>
#include <chrono>
#include "ShaderProgram.h"
#include "Display.h"

#define glCheckError() glCheckError_(__FILE__, __LINE__)

bool initGL( int argc, char** argv, GLFWwindow* &window );

bool loadMedia();

void update();

void init_arrays_buffers();

void render();

GLenum glCheckError_(const char *file, int line);

#endif