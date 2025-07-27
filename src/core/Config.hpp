#pragma once

#include <string>

namespace Config {
// Use JSON to set up configuration data (implement soon)
        extern const std::string modelVertexPath;
        extern const std::string modelFragmentPath;
        extern const std::string lightVertexPath;
        extern const std::string lightFragmentPath;
        extern const std::string terrainVertexPath;
        extern const std::string terrainFragmentPath;
        extern const std::string skyVertexPath;
        extern const std::string skyFragmentPath;
        extern const std::string particleVertexPath;
        extern const std::string particleFragmentPath;
        extern const std::string blurVertexPath;
        extern const std::string blurFragmentPath;
        extern const std::string combineVertexPath;
        extern const std::string combineFragmentPath;
        extern const std::string extractBrightVertexPath;
        extern const std::string extractBrightFragmentPath;
        extern const std::string passThroughFragmentPath;
        extern const std::string passThroughVertexPath;


        extern const std::string ObjectPath;
        extern const std::string ProjectilePath;
        extern const std::string LightPath;
        extern const std::string CameraPath;
        extern const std::string EnvironmentPath;
        extern const std::string ProjectRootDir;
        extern const int SCREEN_WIDTH;
        extern const int SCREEN_HEIGHT;
        extern const int SCREEN_FPS;
        extern const float GRAVITY;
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