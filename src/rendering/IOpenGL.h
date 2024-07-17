#ifndef _IOPENGL
#define _IOPENGL
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/string_cast.hpp>
#include <glm/vec3.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/vector_angle.hpp>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "/home/kevinshaughnessy89/engine/src/Config.h"
#include "stb_image.h"
#include "assimp/Importer.hpp"
#include <iomanip>
#include "assimp/scene.h"
#include "assimp/postprocess.h"
#include "assimp/mesh.h"
#include <rapidjson/document.h>
#include <algorithm>
#include <numeric>
#include <limits>
#include <cstddef>
#include <set>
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
#include <map>
#include <limits>
#include <stdexcept>
#include <Eigen/Dense>
#include <glm/gtc/epsilon.hpp>

enum class AssetType {
    Mesh,
    LightSource,
    GroundPlane
};

struct PhysicsProperties {
        glm::mat3 inertiaTensor;
        glm::mat3 principleAxes;
        glm::vec3 centroid;
};

#endif