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
    Terrain
};

struct PhysicsProperties {
        glm::mat3 inertiaTensor;
        glm::mat3 principleAxes;
        glm::vec3 centroid;
};

#include <iostream>
#include <sstream>
#include <cstdlib>

#define CUSTOM_ASSERT(condition, message, ...) \
    do { \
        if (!(condition)) { \
            std::ostringstream values_stream; \
            CUSTOM_ASSERT_PRINT_VALUES(values_stream, #__VA_ARGS__, __VA_ARGS__); \
            std::cerr << "Assertion failed: " << #condition << "\n" \
                      << "Message: " << message << "\n" \
                      << "Values: " << values_stream.str() << "\n" \
                      << "File: " << __FILE__ << "\n" \
                      << "Line: " << __LINE__ << "\n"; \
            std::abort(); \
        } \
    } while (0)

#define CUSTOM_ASSERT_PRINT_VALUES(stream, ...) \
    CUSTOM_ASSERT_PRINT_VALUES_IMPL(stream, __VA_ARGS__, NULL)

#define CUSTOM_ASSERT_PRINT_VALUES_IMPL(stream, name, value, ...) \
    do { \
        if (name && name[0] != '\0') { \
            stream << name << " = " << value << ", "; \
            CUSTOM_ASSERT_PRINT_VALUES_IMPL(stream, __VA_ARGS__); \
        } \
    } while (0)

// Usage example
// int main() {
//     int x = 5;
//     int y = 7;
//     CUSTOM_ASSERT(x + y == 10, "Sum should be 10", x, y);
//     return 0;
// }

enum class VolumeType {
    ConvexHull,
    OBB,
    Plane,
    Sphere
};

#endif