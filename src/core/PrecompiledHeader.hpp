#pragma once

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
#include "core/Config.hpp"
#include "stbi/stb_image.h"
#include "rendering/AssetFilePath.hpp"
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
#include <random>
#include <unordered_set>
#include <functional>
#include <typeindex>
#include <unordered_map>
#include <cmath>
#include <iostream>
#include <experimental/filesystem>
#include <chrono>
#include <string>
#include <vector>
#include <cstring>
#include <variant>
#include <fstream>
#include <sstream>
#include <utility>
#include <memory>
#include <map>
#include <limits>
#include <stdexcept>
#include <Eigen/Dense>
#include <glm/gtc/epsilon.hpp>
#include <iostream>
#include <sstream>
#include <cstdlib>
#include <any>

inline std::ostream& operator<<(std::ostream& os, const glm::vec3& v) {
    return os << "(" << v.x << ", " << v.y << ", " << v.z << ")";
}

inline std::ostream& operator<<(std::ostream& os, const glm::mat4& mat) {
    os << "mat4(\n";
    for (int row = 0; row < 4; ++row) {
        os << "  ";
        for (int col = 0; col < 4; ++col) {
            os << mat[col][row]; // GLM is column-major
            if (col < 3) os << ", ";
        }
        os << "\n";
    }
    os << ")";
    return os;
}