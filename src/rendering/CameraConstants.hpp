#pragma once

namespace CameraConstants {
glm::vec3 WORLD_UP_AXIS = glm::vec3(0.0f, 1.0f, 0.0f);
glm::vec3 WORLD_FORWARD_AXIS = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 WORLD_RIGHT_AXIS = glm::cross(WORLD_FORWARD_AXIS, WORLD_UP_AXIS);
float headHeight = 1.5f;
float cameraSpeed = 0.05f;
float mouseSensitivity = 1.f;
float terminalVelocity = -12.f;
float gravity = -10.f;
float maxYawRate = 10.f;
float maxPitchRate = 10.f;
};  // namespace CameraConstants