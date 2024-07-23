#ifndef _CONFIG
#define _CONFIG

#include <string>

namespace Config {
// Use JSON to set up configuration data (implement soon)
        extern const std::string VertexPath;
        extern const std::string FragmentPath;
        extern const std::string ObjectPath;
        extern const std::string ProjectilePath;
        extern const std::string LightPath;
        extern const std::string CameraPath;
        extern const std::string EnvironmentPath;
        extern const int SCREEN_WIDTH;
        extern const int SCREEN_HEIGHT;
        extern const int SCREEN_FPS;
        extern const float EPSILON;
        extern const float SLEEP_THRESHOLD;
        extern const float FORCE_EPSILON;
        extern const float TORQUE_EPSILON;
        extern const float VELOCITY_EPSILON;
        extern const float ANGULAR_VELOCITY_EPSILON;
        extern const float VELOCITY_CHANGE_EPSILON;
        extern const float VELOCITY_CHANGE_EPSILON_SQUARED;
        extern const float ANGULAR_VELOCITY_CHANGE_EPSILON;
}

#endif