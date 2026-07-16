#pragma once

#include "core/Config.hpp"

// Populated by DisplayManager (on construction and on window resize via setAspectValues), read by
// anything that needs the camera's perspective parameters without including the whole
// DisplayManager -- same role ShadowState plays for the shadow map data.
namespace DisplayState {
inline float nearPlane = 0.1f;
inline float farPlane = 1000.0f;
inline float perspectiveFOV = 75.0f;
inline float screenWidth = (float)Config::SCREEN_WIDTH;
inline float screenHeight = (float)Config::SCREEN_HEIGHT;
inline float aspect = 0.0f;
inline glm::mat4 perspectiveMatrix = glm::mat4(1.0f);
}  // namespace DisplayState
