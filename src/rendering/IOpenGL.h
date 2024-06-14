#ifndef _IOPENGL
#define _IOPENGL

#define GLM_ENABLE_EXPERIMENTAL

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/string_cast.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <unordered_set>
#include <functional>
#include <unordered_map>
#include <cmath>
#include <iostream>
#include <experimental/filesystem>
#include <chrono>
#include <string>
#include <vector>
#include <cstring>
#include <fstream>
#include <sstream>
#include <utility>
#include <memory>

//Screen Constants
const int SCREEN_WIDTH = 640;
const int SCREEN_HEIGHT = 480;
const int SCREEN_FPS = 60;

#endif