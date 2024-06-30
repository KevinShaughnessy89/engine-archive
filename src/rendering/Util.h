#ifndef _UTIL
#define _UTIL

#include "IOpenGL.h"

class ShaderProgram;
class Display;
class Camera;
class ResourceManager;
class LightManager;
class ProjectileManager;
class PhysicsManager;
class CollisionManager;
class KeyHandling;
class MouseHandling;

bool initGL(int argc, char **argv, GLFWwindow* &window, KeyHandling* _inKeyHandler, MouseHandling* _inMouseHandler);
long getCurrentTimeMillis();

void update();

void render(GLFWwindow* window);

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mods);

void mouse_callback(GLFWwindow*, double xposIn, double yposIn);

void framebuffer_size_callback(GLFWwindow* window, int width, int height);

GLenum glCheckError_(const char *file, int line);

#endif