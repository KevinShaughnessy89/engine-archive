#ifndef _UTIL
#define _UTIL

#include "IOpenGL.h"
#include "ShaderProgram.h"
#include "Display.h"
#include "Camera.h"
#include "ResourceManager.h"
#include "LightManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionManager.hpp"

bool initGL( int argc, char** argv, GLFWwindow* &window );

long getCurrentTimeMillis();

void update();

void render(GLFWwindow* window);

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods);

void mouse_callback(GLFWwindow*, double xposIn, double yposIn);

void framebuffer_size_callback(GLFWwindow* window, int width, int height);

GLenum glCheckError_(const char *file, int line);

#endif