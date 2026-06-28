#pragma once

namespace CameraConstants {
const glm::vec3 WORLD_UP_AXIS = glm::vec3(0.0f, 1.0f, 0.0f);
const glm::vec3 WORLD_FORWARD_AXIS = glm::vec3(0.0f, 0.0f, -1.0f);
const glm::vec3 WORLD_RIGHT_AXIS = glm::cross(WORLD_FORWARD_AXIS, WORLD_UP_AXIS);
inline float headHeight = 1.5f;
inline float cameraSpeed = 0.05f;
inline float mouseSensitivity = 1.f;
inline float terminalVelocity = -12.f;
inline float gravity = -10.f;
inline float maxYawRate = 10.f;
inline float maxPitchRate = 10.f;
};  // namespace CameraConstants